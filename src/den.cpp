// Đèn Yeelight qua LAN (2.2.0) — xem den.h.
// Tài liệu giao thức: "Yeelight WiFi Light Inter-Operation Specification" (SSDP cổng 1982,
// lệnh JSON + "\r\n" qua TCP 55443). Đèn giới hạn ~60 lệnh/phút mỗi kết nối: thanh kéo trên
// màn gửi thưa (man_den.cpp) và ở đây gộp lệnh cùng loại, chỉ gửi giá trị cuối.
#include "den.h"
#include <WiFi.h>
#include <NetworkClient.h>
#include <NetworkUdp.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include "esp_heap_caps.h"

static SemaphoreHandle_t khoa;
static TaskHandle_t task_h;
static DenTrangThai tt;            // giữ khoa khi đọc/ghi
static bool doi = false;
static volatile bool dang_mo = false;
// Lệnh chờ gửi (-1 = không có). Bấm/kéo nhiều lần chỉ giữ giá trị cuối.
static int c_bat = -1, c_sang = -1, c_ct = -1;
static int64_t c_mau = -1;
static bool c_tim = false;

#define KHOA()  xSemaphoreTake(khoa, portMAX_DELAY)
#define MO()    xSemaphoreGive(khoa)

struct PsAlloc : ArduinoJson::Allocator {
  void *allocate(size_t n) override { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM); }
  void deallocate(void *p) override { heap_caps_free(p); }
  void *reallocate(void *p, size_t n) override { return heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM); }
};
static PsAlloc ps_alloc;

static void dat_tinh(DenTinh t) {
  KHOA();
  if (tt.tinh != t) { tt.tinh = t; doi = true; }
  MO();
}

// ── SSDP: hỏi "wifi_bulb" vào nhóm multicast, đèn trả lời thẳng về cổng mình ──────────
// Lấy giá trị dòng "khoa: ..." (không phân biệt hoa thường) trong gói trả lời.
static bool lay_dau(const char *b, const char *k, char *ra, size_t n) {
  size_t lk = strlen(k);
  for (const char *p = b; *p; p++) {
    if ((p == b || p[-1] == '\n') && !strncasecmp(p, k, lk) && p[lk] == ':') {
      p += lk + 1;
      while (*p == ' ') p++;
      size_t i = 0;
      while (*p && *p != '\r' && *p != '\n' && i < n - 1) ra[i++] = *p++;
      ra[i] = 0;
      return true;
    }
  }
  return false;
}

static char goi[1024];   // ngoài stack task (stack nằm RAM trong, giữ nhỏ)

static bool doc_ssdp(const char *b) {
  static char v[400];
  if (!lay_dau(b, "Location", v, sizeof v)) return false;
  const char *p = strstr(v, "yeelight://");
  if (!p) return false;
  p += 11;
  char ip[16]; size_t i = 0;
  while (*p && *p != ':' && i < sizeof ip - 1) ip[i++] = *p++;
  ip[i] = 0;
  if (!i) return false;
  KHOA();
  snprintf(tt.ip, sizeof tt.ip, "%s", ip);
  if (lay_dau(b, "name", v, sizeof v)) snprintf(tt.ten, sizeof tt.ten, "%s", v);
  if (lay_dau(b, "model", v, sizeof v)) snprintf(tt.model, sizeof tt.model, "%s", v);
  if (lay_dau(b, "support", v, sizeof v)) {
    tt.co_mau = strstr(v, "set_rgb") != nullptr;
    tt.co_ct = strstr(v, "set_ct_abx") != nullptr;
  }
  if (lay_dau(b, "power", v, sizeof v)) tt.bat = !strcmp(v, "on");
  if (lay_dau(b, "bright", v, sizeof v)) tt.sang = atoi(v);
  if (lay_dau(b, "ct", v, sizeof v)) tt.ct = atoi(v);
  if (lay_dau(b, "rgb", v, sizeof v)) tt.rgb = strtoul(v, nullptr, 10);
  if (lay_dau(b, "color_mode", v, sizeof v)) tt.che_do = atoi(v);
  doi = true;
  MO();
  return true;
}

static bool tim() {
  static const char HOI[] = "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1982\r\n"
                            "MAN: \"ssdp:discover\"\r\nST: wifi_bulb\r\n";
  NetworkUDP udp;
  if (!udp.begin(51982)) return false;
  bool thay = false;
  for (int lan = 0; lan < 3 && !thay && dang_mo; lan++) {
    udp.beginPacket(IPAddress(239, 255, 255, 250), 1982);
    udp.write((const uint8_t *)HOI, sizeof HOI - 1);
    udp.endPacket();
    uint32_t t0 = millis();
    while (millis() - t0 < 1500 && !thay) {
      if (udp.parsePacket() > 0) {
        int k = udp.read(goi, sizeof goi - 1);
        goi[k > 0 ? k : 0] = 0;
        thay = doc_ssdp(goi);
      }
      vTaskDelay(pdMS_TO_TICKS(30));
    }
  }
  udp.stop();
  return thay;
}

// IP + đèn có màu không, lưu để lần sau dò hỏng (router chặn multicast) vẫn nối được.
static void luu_den() {
  Preferences p;
  p.begin("manhinh", false);
  p.putString("den_ip", tt.ip);
  p.putBool("den_mau", tt.co_mau);
  p.putBool("den_ct", tt.co_ct);
  p.end();
}

static bool doc_den_luu() {
  Preferences p;
  p.begin("manhinh", true);
  String ip = p.getString("den_ip", "");
  bool mau = p.getBool("den_mau", false), ct = p.getBool("den_ct", true);
  p.end();
  if (ip.isEmpty()) return false;
  KHOA();
  snprintf(tt.ip, sizeof tt.ip, "%s", ip.c_str());
  tt.co_mau = mau;
  tt.co_ct = ct;
  MO();
  return true;
}

// ── TCP 55443 ─────────────────────────────────────────────────────────────────
static NetworkClient tcp;
static char dong[512];
static int n_dong = 0;
static int id_tiep = 10;
static const int ID_PROP = 1;
static uint32_t lan_gui = 0, lan_prop = 0;

static void gui(const char *method, const char *params, int id = 0) {
  char b[160];
  if (!id) { id = id_tiep++; if (id_tiep > 30000) id_tiep = 10; }
  int n = snprintf(b, sizeof b, "{\"id\":%d,\"method\":\"%s\",\"params\":[%s]}\r\n", id, method, params);
  tcp.write((const uint8_t *)b, n);
  lan_gui = millis();
}

static void hoi_trang_thai() {
  gui("get_prop", "\"power\",\"bright\",\"ct\",\"rgb\",\"color_mode\"", ID_PROP);
  lan_prop = millis();
}

// Giá trị trong "props"/"result" có lúc là chuỗi ("50"), có lúc là số.
static long so(JsonVariantConst v) {
  if (v.is<const char *>()) return strtol(v.as<const char *>(), nullptr, 10);
  return v.as<long>();
}

static void ap_thuoc_tinh(JsonObjectConst p) {
  KHOA();
  if (!p["power"].isNull()) tt.bat = !strcmp(p["power"] | "", "on");
  if (!p["bright"].isNull()) tt.sang = so(p["bright"]);
  if (!p["ct"].isNull()) tt.ct = so(p["ct"]);
  if (!p["rgb"].isNull()) tt.rgb = so(p["rgb"]);
  if (!p["color_mode"].isNull()) tt.che_do = so(p["color_mode"]);
  doi = true;
  MO();
}

static void xu_ly_dong(const char *s) {
  JsonDocument doc(&ps_alloc);
  if (deserializeJson(doc, s)) return;
  if (!strcmp(doc["method"] | "", "props")) { ap_thuoc_tinh(doc["params"]); return; }
  if (doc["error"].is<JsonObjectConst>()) {
    KHOA();
    snprintf(tt.loi, sizeof tt.loi, "Đèn báo lỗi: %s", doc["error"]["message"] | "?");
    doi = true;
    MO();
    hoi_trang_thai();                 // lệnh hỏng: lấy lại trạng thái thật thay số đoán trước
    return;
  }
  if ((doc["id"] | 0) == ID_PROP) {
    JsonArrayConst r = doc["result"];
    if (r.size() < 5) return;
    KHOA();
    tt.bat = !strcmp(r[0] | "", "on");
    tt.sang = so(r[1]);
    if (so(r[2])) tt.ct = so(r[2]);
    tt.rgb = so(r[3]);
    if (so(r[4])) tt.che_do = so(r[4]);
    tt.loi[0] = 0;
    doi = true;
    MO();
  }
}

static void doc_tcp() {
  while (tcp.available()) {
    int c = tcp.read();
    if (c < 0) break;
    if (c == '\n') {
      dong[n_dong] = 0;
      if (n_dong) xu_ly_dong(dong);
      n_dong = 0;
    } else if (c != '\r' && n_dong < (int)sizeof dong - 1) {
      dong[n_dong++] = c;
    }
  }
}

// Gửi một lệnh đang chờ (cách nhau ≥ 250 ms). Đèn đang tắt mà đổi sáng/màu thì bật trước.
static void gui_lenh() {
  if (millis() - lan_gui < 250) return;
  KHOA();
  int bat = c_bat, sang = c_sang, ct = c_ct;
  int64_t mau = c_mau;
  bool dang_bat = tt.bat, co_ct = tt.co_ct, co_mau = tt.co_mau;
  c_bat = c_sang = c_ct = -1;
  c_mau = -1;
  MO();
  char p[64];
  if (bat >= 0) gui("set_power", bat ? "\"on\",\"smooth\",300" : "\"off\",\"smooth\",300");
  bool can_bat = bat < 0 && !dang_bat && (sang > 0 || (ct > 0 && co_ct) || (mau >= 0 && co_mau));
  if (can_bat) gui("set_power", "\"on\",\"smooth\",300");
  if (ct > 0 && co_ct) { snprintf(p, sizeof p, "%d,\"smooth\",300", ct); gui("set_ct_abx", p); }
  if (mau >= 0 && co_mau) { snprintf(p, sizeof p, "%lu,\"smooth\",300", (unsigned long)mau); gui("set_rgb", p); }
  if (sang > 0) { snprintf(p, sizeof p, "%d,\"smooth\",200", sang); gui("set_bright", p); }
}

static void ngu(uint32_t ms) {          // chờ, nhưng dậy sớm nếu app đóng
  for (uint32_t t = 0; t < ms && dang_mo; t += 50) vTaskDelay(pdMS_TO_TICKS(50));
}

static void task(void *) {
  bool da_doc_luu = false;
  int hong = 0;
  for (;;) {
    if (!dang_mo) {
      if (tcp.connected()) tcp.stop();
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    if (WiFi.status() != WL_CONNECTED) {
      if (tcp.connected()) tcp.stop();
      dat_tinh(DEN_MAT);
      ngu(1000);
      continue;
    }
    if (!da_doc_luu) { da_doc_luu = true; doc_den_luu(); }

    KHOA();
    bool tim_lai = c_tim || !tt.ip[0];
    c_tim = false;
    MO();
    if (tim_lai) {
      if (tcp.connected()) tcp.stop();
      dat_tinh(DEN_DANG_TIM);
      if (tim()) { luu_den(); hong = 0; }
      else {
        bool co_ip = doc_den_luu();       // router chặn multicast: thử IP lần trước
        if (!co_ip) { dat_tinh(DEN_KHONG_THAY); ngu(15000); continue; }
      }
    }

    if (!tcp.connected()) {
      dat_tinh(DEN_DANG_NOI);
      char ip[16];
      KHOA(); snprintf(ip, sizeof ip, "%s", tt.ip); MO();
      IPAddress dia_chi;
      if (dia_chi.fromString(ip) && tcp.connect(dia_chi, 55443, 1500)) {
        tcp.setNoDelay(true);
        n_dong = 0;
        hong = 0;
        hoi_trang_thai();
        dat_tinh(DEN_SAN);
      } else {
        tcp.stop();
        dat_tinh(DEN_MAT);
        // Hai lần không nối được: có thể router cấp IP khác cho đèn → dò lại.
        if (++hong >= 2) { KHOA(); c_tim = true; MO(); hong = 0; }
        ngu(3000);
        continue;
      }
    }

    doc_tcp();
    gui_lenh();
    if (millis() - lan_prop > 30000) hoi_trang_thai();   // đồng bộ lại phòng lỡ "props"
    vTaskDelay(pdMS_TO_TICKS(30));
  }
}

void den_mo(bool mo) {
  if (mo && !task_h) {
    khoa = xSemaphoreCreateMutex();
    // CPU1 cùng task tiền về (watchdog chỉ canh IDLE0); stack nhỏ, bộ đệm để ngoài stack.
    xTaskCreatePinnedToCore(task, "den", 5120, nullptr, 1, &task_h, 1);
  }
  dang_mo = mo;
}

void den_bat(bool b) {
  if (!task_h) return;
  KHOA(); c_bat = b; tt.bat = b; tt.loi[0] = 0; doi = true; MO();
}
void den_sang(int v) {
  if (!task_h) return;
  v = constrain(v, 1, 100);
  KHOA(); c_sang = v; tt.sang = v; tt.bat = true; doi = true; MO();
}
void den_ct(int k) {
  if (!task_h) return;
  KHOA(); c_ct = k; tt.ct = k; tt.che_do = 2; tt.bat = true; doi = true; MO();
}
void den_mau(uint32_t rgb) {
  if (!task_h) return;
  KHOA(); c_mau = rgb & 0xFFFFFF; tt.rgb = rgb & 0xFFFFFF; tt.che_do = 1; tt.bat = true; doi = true; MO();
}
void den_tim_lai() {
  if (!task_h) return;
  KHOA(); c_tim = true; tt.ip[0] = 0; doi = true; MO();
}

bool den_lay(DenTrangThai &out) {
  if (!task_h) return false;
  KHOA();
  bool d = doi;
  if (d) { out = tt; doi = false; }
  MO();
  return d;
}
