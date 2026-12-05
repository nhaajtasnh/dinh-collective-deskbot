// Đèn Yeelight qua LAN — xem den.h.
// Tài liệu giao thức: "Yeelight WiFi Light Inter-Operation Specification" (SSDP cổng 1982,
// lệnh JSON + "\r\n" qua TCP 55443). Mỗi đèn giới hạn ~60 lệnh/phút mỗi kết nối: thanh kéo
// trên màn gửi thưa (man_den.cpp) và ở đây gộp lệnh cùng loại, chỉ gửi giá trị cuối.
#include "den.h"
#include <WiFi.h>
#include <NetworkClient.h>
#include <NetworkUdp.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include "esp_heap_caps.h"

#define KHOA()  xSemaphoreTake(khoa, portMAX_DELAY)
#define MO()    xSemaphoreGive(khoa)

static SemaphoreHandle_t khoa;
static TaskHandle_t task_h;
static DsDen *ds;                 // PSRAM; giữ khoa khi đọc/ghi
static bool doi = false;
static volatile bool dang_mo = false;
static volatile uint32_t giu_den = 0;   // millis() hết hạn giữ của trang web
static bool can_quet = true;

// Lệnh chờ gửi của từng đèn (-1 = không có). Bấm/kéo nhiều lần chỉ giữ giá trị cuối.
struct Lenh { int8_t bat; int8_t nhay; int16_t sang; int16_t ct; int32_t mau; };
static Lenh lenh[DEN_TOI_DA];

// Kết nối từng đèn. Bộ đệm dòng nằm PSRAM (RAM trong để dành cho Mbed TLS).
static NetworkClient tcp[DEN_TOI_DA];
static char *dong[DEN_TOI_DA];
static int n_dong[DEN_TOI_DA];
static uint32_t lan_thu[DEN_TOI_DA], lan_gui[DEN_TOI_DA], lan_prop[DEN_TOI_DA];
static const int DONG_TOI_DA = 512;
static const int ID_PROP = 1;
static int id_tiep = 10;

struct PsAlloc : ArduinoJson::Allocator {
  void *allocate(size_t n) override { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM); }
  void deallocate(void *p) override { heap_caps_free(p); }
  void *reallocate(void *p, size_t n) override { return heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM); }
};
static PsAlloc ps_alloc;

static void xoa_lenh(int i) { lenh[i] = {-1, 0, -1, -1, -1}; }

static void ten_mac_dinh(Den &d) {     // chưa đặt tên: "Đèn" + 4 ký tự cuối của id
  size_t n = strlen(d.id);
  snprintf(d.ten, sizeof d.ten, "Đèn %s", n > 4 ? d.id + n - 4 : d.id);
}

// ── Lưu / đọc NVS ────────────────────────────────────────────────────────────
// Gọi khi ĐANG giữ khoa.
static void luu_khi_giu() {
  String s, p;
  for (int i = 0; i < ds->n; i++) {
    const Den &d = ds->d[i];
    s += String(d.id) + '\t' + d.ip + '\t' + String((int)d.phong) + '\t' + (d.co_mau ? '1' : '0') + '\t' +
         (d.co_ct ? '1' : '0') + '\t' + d.ten + '\n';
  }
  for (int i = 0; i < ds->n_phong; i++) p += String(ds->phong[i]) + '\n';
  Preferences pr;
  pr.begin("manhinh", false);
  pr.putString("den_ds", s);
  pr.putString("den_phong", p);
  pr.end();
}

void den_luu() {
  if (!task_h) return;
  KHOA(); luu_khi_giu(); MO();
}

// Tách "a\tb\tc" tại chỗ; trả số trường.
static int tach(char *s, char **truong, int toi_da) {
  int n = 0;
  truong[n++] = s;
  for (char *p = s; *p && n < toi_da; p++)
    if (*p == '\t') { *p = 0; truong[n++] = p + 1; }
  return n;
}

static void doc_luu() {
  Preferences pr;
  pr.begin("manhinh", true);
  String s = pr.getString("den_ds", ""), p = pr.getString("den_phong", "");
  pr.end();
  KHOA();
  ds->n = 0;
  ds->n_phong = 0;
  int a = 0;
  while (a < (int)p.length() && ds->n_phong < PHONG_TOI_DA) {
    int b = p.indexOf('\n', a);
    if (b < 0) b = p.length();
    String t = p.substring(a, b);
    t.trim();
    if (t.length()) snprintf(ds->phong[ds->n_phong++], sizeof ds->phong[0], "%s", t.c_str());
    a = b + 1;
  }
  a = 0;
  while (a < (int)s.length() && ds->n < DEN_TOI_DA) {
    int b = s.indexOf('\n', a);
    if (b < 0) b = s.length();
    char dong_l[160];
    snprintf(dong_l, sizeof dong_l, "%s", s.substring(a, b).c_str());
    a = b + 1;
    char *f[6];
    if (tach(dong_l, f, 6) < 6 || !f[0][0]) continue;
    Den &d = ds->d[ds->n++];
    memset(&d, 0, sizeof d);
    snprintf(d.id, sizeof d.id, "%s", f[0]);
    snprintf(d.ip, sizeof d.ip, "%s", f[1]);
    d.phong = atoi(f[2]);
    if (d.phong >= ds->n_phong) d.phong = -1;
    d.co_mau = f[3][0] == '1';
    d.co_ct = f[4][0] == '1';
    snprintf(d.ten, sizeof d.ten, "%s", f[5]);
    if (!d.ten[0]) ten_mac_dinh(d);
    d.ct = 4000;
    d.che_do = 2;
  }
  ds->phien++;
  doi = true;
  MO();
}

// ── SSDP: hỏi "wifi_bulb" vào nhóm multicast, mọi đèn trả lời thẳng về cổng mình ──────
// Không chặn: gửi 5 lượt cách 0,8 giây, mỗi vòng task đọc gói trả về, sau 5 giây thì xong.
// Từ 3.1.0 còn nghe luôn nhóm multicast trong lúc app/trang mở: đèn tự báo "NOTIFY" khi vừa
// có điện / định kỳ, bắt được cả đèn lỡ trả lời lượt dò (Wi-Fi nhiều điểm phát hay rơi gói UDP).
static NetworkUDP udp, udp_nghe;
static bool nghe_chay = false;
static bool quet_chay = false;
static uint32_t quet_bat_dau = 0;
static int quet_lan = 0;
static char goi[1024];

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

static void doc_ssdp(const char *b) {
  static char v[400];
  char id[20], ip[16];
  if (!lay_dau(b, "id", id, sizeof id) || !lay_dau(b, "Location", v, sizeof v)) return;
  const char *p = strstr(v, "yeelight://");
  if (!p) return;
  p += 11;
  size_t k = 0;
  while (*p && *p != ':' && k < sizeof ip - 1) ip[k++] = *p++;
  ip[k] = 0;
  if (!k) return;
  KHOA();
  int i = 0;
  while (i < ds->n && strcmp(ds->d[i].id, id)) i++;
  if (i == ds->n) {                      // đèn thêm tay theo IP (id "ip:…") nay tự báo: nhận id thật
    for (int j = 0; j < ds->n; j++)
      if (!strncmp(ds->d[j].id, "ip:", 3) && !strcmp(ds->d[j].ip, ip)) {
        snprintf(ds->d[j].id, sizeof ds->d[j].id, "%s", id);
        i = j;
        ds->phien++;
        luu_khi_giu();
        break;
      }
  }
  bool moi = i == ds->n;
  if (moi) {
    if (ds->n >= DEN_TOI_DA) { MO(); return; }
    Den &d = ds->d[ds->n++];
    memset(&d, 0, sizeof d);
    snprintf(d.id, sizeof d.id, "%s", id);
    d.phong = -1;
    d.ct = 4000;
    d.che_do = 2;
    ds->phien++;
  }
  Den &d = ds->d[i];
  if (strcmp(d.ip, ip)) {                // IP đổi (router cấp lại): ngắt để nối IP mới
    snprintf(d.ip, sizeof d.ip, "%s", ip);
    tcp[i].stop();
    lan_thu[i] = 0;
  }
  if (lay_dau(b, "model", v, sizeof v)) snprintf(d.model, sizeof d.model, "%s", v);
  if (lay_dau(b, "support", v, sizeof v)) {
    d.co_mau = strstr(v, "set_rgb") != nullptr;
    d.co_ct = strstr(v, "set_ct_abx") != nullptr;
  }
  if (lay_dau(b, "power", v, sizeof v)) d.bat = !strcmp(v, "on");
  if (lay_dau(b, "bright", v, sizeof v)) d.sang = atoi(v);
  if (lay_dau(b, "ct", v, sizeof v) && atoi(v)) d.ct = atoi(v);
  if (lay_dau(b, "rgb", v, sizeof v)) d.rgb = strtoul(v, nullptr, 10);
  if (lay_dau(b, "color_mode", v, sizeof v) && atoi(v)) d.che_do = atoi(v);
  // Tên đặt trong bo (trang /den) được ưu tiên; chưa có thì lấy tên đèn tự báo, rồi tên mặc định.
  if (!d.ten[0]) {
    if (lay_dau(b, "name", v, sizeof v) && v[0]) snprintf(d.ten, sizeof d.ten, "%s", v);
    else ten_mac_dinh(d);
  }
  doi = true;
  MO();
}

static void quet_buoc() {
  static const char HOI[] = "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1982\r\n"
                            "MAN: \"ssdp:discover\"\r\nST: wifi_bulb\r\n";
  if (!quet_chay) {
    if (!udp.begin(51982)) return;
    quet_chay = true;
    quet_bat_dau = millis();
    quet_lan = 0;
    KHOA(); ds->dang_quet = true; doi = true; MO();
  }
  uint32_t qua = millis() - quet_bat_dau;
  if (quet_lan < 5 && qua >= (uint32_t)quet_lan * 800) {
    udp.beginPacket(IPAddress(239, 255, 255, 250), 1982);
    udp.write((const uint8_t *)HOI, sizeof HOI - 1);
    udp.endPacket();
    quet_lan++;
  }
  while (udp.parsePacket() > 0) {
    int k = udp.read(goi, sizeof goi - 1);
    goi[k > 0 ? k : 0] = 0;
    doc_ssdp(goi);
  }
  if (qua > 5000) {
    udp.stop();
    quet_chay = false;
    can_quet = false;
    KHOA(); ds->dang_quet = false; doi = true; luu_khi_giu(); MO();
  }
}

// ── TCP 55443 ─────────────────────────────────────────────────────────────────
static void gui(int i, const char *method, const char *params, int id = 0) {
  char b[200];
  if (!id) { id = id_tiep++; if (id_tiep > 30000) id_tiep = 10; }
  int n = snprintf(b, sizeof b, "{\"id\":%d,\"method\":\"%s\",\"params\":[%s]}\r\n", id, method, params);
  tcp[i].write((const uint8_t *)b, n);
  lan_gui[i] = millis();
}

static void hoi_trang_thai(int i) {
  gui(i, "get_prop", "\"power\",\"bright\",\"ct\",\"rgb\",\"color_mode\"", ID_PROP);
  lan_prop[i] = millis();
}

// Giá trị trong "props"/"result" có lúc là chuỗi ("50"), có lúc là số.
static long so(JsonVariantConst v) {
  if (v.is<const char *>()) return strtol(v.as<const char *>(), nullptr, 10);
  return v.as<long>();
}

static void xu_ly_dong(int i, const char *s) {
  JsonDocument doc(&ps_alloc);
  if (deserializeJson(doc, s)) return;
  KHOA();
  Den &d = ds->d[i];
  if (!strcmp(doc["method"] | "", "props")) {
    JsonObjectConst p = doc["params"];
    if (!p["power"].isNull()) d.bat = !strcmp(p["power"] | "", "on");
    if (!p["bright"].isNull()) d.sang = so(p["bright"]);
    if (!p["ct"].isNull()) d.ct = so(p["ct"]);
    if (!p["rgb"].isNull()) d.rgb = so(p["rgb"]);
    if (!p["color_mode"].isNull()) d.che_do = so(p["color_mode"]);
    doi = true;
  } else if (doc["error"].is<JsonObjectConst>()) {
    snprintf(ds->loi, sizeof ds->loi, "%s: %s", d.ten, doc["error"]["message"] | "?");
    doi = true;
    lan_prop[i] = 0;                    // lệnh hỏng: lấy lại trạng thái thật thay số đoán trước
  } else if ((doc["id"] | 0) == ID_PROP) {
    JsonArrayConst r = doc["result"];
    if (r.size() >= 5) {
      d.bat = !strcmp(r[0] | "", "on");
      d.sang = so(r[1]);
      if (so(r[2])) d.ct = so(r[2]);
      d.rgb = so(r[3]);
      if (so(r[4])) d.che_do = so(r[4]);
      doi = true;
    }
  }
  MO();
}

static void doc_tcp(int i) {
  while (tcp[i].available()) {
    int c = tcp[i].read();
    if (c < 0) break;
    if (c == '\n') {
      dong[i][n_dong[i]] = 0;
      if (n_dong[i]) xu_ly_dong(i, dong[i]);
      n_dong[i] = 0;
    } else if (c != '\r' && n_dong[i] < DONG_TOI_DA - 1) {
      dong[i][n_dong[i]++] = c;
    }
  }
}

// Gửi lệnh đang chờ của đèn i (cách nhau ≥ 250 ms). Đèn đang tắt mà đổi sáng/màu thì bật trước.
static void gui_lenh(int i) {
  if (millis() - lan_gui[i] < 250) return;
  KHOA();
  Lenh l = lenh[i];
  xoa_lenh(i);
  bool dang_bat = ds->d[i].bat, co_ct = ds->d[i].co_ct, co_mau = ds->d[i].co_mau;
  MO();
  char p[96];
  if (l.bat >= 0) gui(i, "set_power", l.bat ? "\"on\",\"smooth\",300" : "\"off\",\"smooth\",300");
  bool doi_mau = l.sang > 0 || (l.ct > 0 && co_ct) || (l.mau >= 0 && co_mau);
  if (l.bat < 0 && !dang_bat && doi_mau) gui(i, "set_power", "\"on\",\"smooth\",300");
  if (l.ct > 0 && co_ct) { snprintf(p, sizeof p, "%d,\"smooth\",300", l.ct); gui(i, "set_ct_abx", p); }
  if (l.mau >= 0 && co_mau) { snprintf(p, sizeof p, "%ld,\"smooth\",300", (long)l.mau); gui(i, "set_rgb", p); }
  if (l.sang > 0) { snprintf(p, sizeof p, "%d,\"smooth\",200", l.sang); gui(i, "set_bright", p); }
  if (l.nhay) {
    // 3 lần sáng/mờ. Đang tắt thì bật lên nháy rồi tắt lại (action 2), đang bật thì về như cũ (0).
    if (!dang_bat) gui(i, "set_power", "\"on\"");
    snprintf(p, sizeof p, "6,%d,\"400,2,4000,100,400,2,4000,5\"", dang_bat ? 0 : 2);
    gui(i, "start_cf", p);
  }
}

static void nghe_buoc() {
  if (!nghe_chay) {
    if (!udp_nghe.beginMulticast(IPAddress(239, 255, 255, 250), 1982)) return;
    nghe_chay = true;
  }
  while (udp_nghe.parsePacket() > 0) {   // gói M-SEARCH của chính mình không có id/Location: bỏ qua
    int k = udp_nghe.read(goi, sizeof goi - 1);
    goi[k > 0 ? k : 0] = 0;
    doc_ssdp(goi);
  }
}

// Xoá đèn (trang /den) làm trong task vì task đang dùng tcp[]/lenh[] theo chỉ số.
static char xoa_cho[DEN_TOI_DA][20];
static volatile int n_xoa_cho = 0;

static void xoa_buoc() {
  if (!n_xoa_cho) return;
  for (int i = 0; i < DEN_TOI_DA; i++) { tcp[i].stop(); lan_thu[i] = 0; n_dong[i] = 0; xoa_lenh(i); }
  KHOA();
  for (int x = 0; x < n_xoa_cho; x++) {
    for (int i = 0; i < ds->n; i++) {
      if (strcmp(ds->d[i].id, xoa_cho[x])) continue;
      for (int j = i; j < ds->n - 1; j++) ds->d[j] = ds->d[j + 1];
      ds->n--;
      break;
    }
  }
  n_xoa_cho = 0;
  for (int i = 0; i < ds->n; i++) ds->d[i].noi = false;
  ds->phien++;
  doi = true;
  luu_khi_giu();
  MO();
}

static void dong_het() {
  for (int i = 0; i < DEN_TOI_DA; i++) if (tcp[i].connected()) tcp[i].stop();
  if (quet_chay) { udp.stop(); quet_chay = false; }
  if (nghe_chay) { udp_nghe.stop(); nghe_chay = false; }
  KHOA();
  for (int i = 0; i < ds->n; i++) ds->d[i].noi = false;
  MO();
}

static void dat_tinh(DenTinh t) {
  KHOA();
  if (ds->tinh != t) { ds->tinh = t; doi = true; }
  MO();
}

static void task(void *) {
  doc_luu();
  bool dang_hoat = false;
  for (;;) {
    bool hoat = dang_mo || (giu_den && (int32_t)(giu_den - millis()) > 0);
    if (!hoat) {
      if (dang_hoat) { dong_het(); dang_hoat = false; }
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    if (!dang_hoat) { dang_hoat = true; can_quet = true; }   // mỗi lần mở app: dò lại
    if (WiFi.status() != WL_CONNECTED) {
      dong_het();
      dat_tinh(DEN_MAT);
      vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }
    xoa_buoc();
    if (can_quet) quet_buoc();
    nghe_buoc();

    KHOA();
    int n = ds->n;
    MO();
    for (int i = 0; i < n; i++) {
      if (!tcp[i].connected()) {
        bool vua_noi = false;
        KHOA(); bool da_noi = ds->d[i].noi; char ip[16]; snprintf(ip, sizeof ip, "%s", ds->d[i].ip); MO();
        if (da_noi) { KHOA(); ds->d[i].noi = false; doi = true; MO(); }
        if (lan_thu[i] && millis() - lan_thu[i] < 8000) continue;   // đèn mất điện: 8 giây thử lại
        lan_thu[i] = millis();
        IPAddress dc;
        if (dc.fromString(ip) && tcp[i].connect(dc, 55443, 800)) {
          tcp[i].setNoDelay(true);
          n_dong[i] = 0;
          vua_noi = true;
          hoi_trang_thai(i);
        } else {
          tcp[i].stop();
        }
        if (vua_noi) { KHOA(); ds->d[i].noi = true; doi = true; MO(); }
        continue;
      }
      doc_tcp(i);
      gui_lenh(i);
      if (millis() - lan_prop[i] > 30000) hoi_trang_thai(i);   // đồng bộ lại phòng lỡ "props"
    }
    dat_tinh(n ? DEN_SAN : (can_quet ? DEN_DANG_TIM : DEN_KHONG_THAY));
    vTaskDelay(pdMS_TO_TICKS(30));
  }
}

static void dung_task() {
  if (task_h) return;
  khoa = xSemaphoreCreateMutex();
  ds = (DsDen *)heap_caps_calloc(1, sizeof(DsDen), MALLOC_CAP_SPIRAM);
  for (int i = 0; i < DEN_TOI_DA; i++) {
    dong[i] = (char *)heap_caps_malloc(DONG_TOI_DA, MALLOC_CAP_SPIRAM);
    xoa_lenh(i);
  }
  // CPU1 cùng task tiền về (watchdog chỉ canh IDLE0); stack nhỏ, bộ đệm để ngoài stack.
  xTaskCreatePinnedToCore(task, "den", 6144, nullptr, 1, &task_h, 1);
}

void den_mo(bool mo) {
  if (mo) dung_task();
  dang_mo = mo;
}

void den_giu() {
  dung_task();
  giu_den = millis() + 3UL * 60 * 1000;
}

static bool hop_le(int i) { return task_h && i >= 0 && i < ds->n; }

void den_bat(int i, bool b) {
  if (!hop_le(i)) return;
  KHOA(); lenh[i].bat = b; ds->d[i].bat = b; ds->loi[0] = 0; doi = true; MO();
}
void den_bat_phong(int p, bool b) {
  if (!task_h) return;
  KHOA();
  for (int i = 0; i < ds->n; i++)
    if (ds->d[i].phong == p && ds->d[i].noi) { lenh[i].bat = b; ds->d[i].bat = b; }
  ds->loi[0] = 0;
  doi = true;
  MO();
}
void den_sang(int i, int v) {
  if (!hop_le(i)) return;
  v = constrain(v, 1, 100);
  KHOA(); lenh[i].sang = v; ds->d[i].sang = v; ds->d[i].bat = true; doi = true; MO();
}
void den_ct(int i, int k) {
  if (!hop_le(i)) return;
  KHOA(); lenh[i].ct = k; ds->d[i].ct = k; ds->d[i].che_do = 2; ds->d[i].bat = true; doi = true; MO();
}
void den_mau(int i, uint32_t rgb) {
  if (!hop_le(i)) return;
  KHOA(); lenh[i].mau = rgb & 0xFFFFFF; ds->d[i].rgb = rgb & 0xFFFFFF; ds->d[i].che_do = 1; ds->d[i].bat = true; doi = true; MO();
}
void den_nhay(int i) {
  if (!hop_le(i)) return;
  KHOA(); lenh[i].nhay = 1; MO();
}
void den_tim_lai() {
  if (!task_h) return;
  KHOA(); can_quet = true; ds->loi[0] = 0; doi = true; MO();
}

bool den_lay(DsDen &out) {
  if (!task_h) return false;
  KHOA();
  bool d = doi;
  if (d) { out = *ds; doi = false; }
  MO();
  return d;
}

void den_doc(DsDen &out) {
  if (!task_h) { memset(&out, 0, sizeof out); return; }
  KHOA(); out = *ds; MO();
}

int den_tim_id(const char *id) {
  if (!task_h) return -1;
  KHOA();
  int k = -1;
  for (int i = 0; i < ds->n; i++) if (!strcmp(ds->d[i].id, id)) k = i;
  MO();
  return k;
}

void den_dat_phong(const String &s) {
  if (!task_h) return;
  KHOA();
  int cu = ds->n_phong;
  ds->n_phong = 0;
  int a = 0;
  while (a < (int)s.length() && ds->n_phong < PHONG_TOI_DA) {
    int b = s.indexOf('\n', a);
    if (b < 0) b = s.length();
    String t = s.substring(a, b);
    t.trim();
    if (t.length()) snprintf(ds->phong[ds->n_phong++], sizeof ds->phong[0], "%s", t.c_str());
    a = b + 1;
  }
  if (ds->n_phong < cu)
    for (int i = 0; i < ds->n; i++) if (ds->d[i].phong >= ds->n_phong) ds->d[i].phong = -1;
  ds->phien++;
  doi = true;
  MO();
}

void den_dat_den(const char *id, const String &ten, int phong) {
  if (!task_h) return;
  KHOA();
  for (int i = 0; i < ds->n; i++) {
    if (strcmp(ds->d[i].id, id)) continue;
    String t = ten;
    t.trim();
    t.replace("\t", " ");
    if (t.length()) snprintf(ds->d[i].ten, sizeof ds->d[i].ten, "%s", t.c_str());
    else ten_mac_dinh(ds->d[i]);
    ds->d[i].phong = phong >= 0 && phong < ds->n_phong ? phong : -1;
  }
  ds->phien++;
  doi = true;
  MO();
}

// Thêm đèn theo IP (trang /den): khi lượt dò SSDP không tới được đèn (Wi-Fi nhiều điểm phát
// chặn multicast…) mà TCP 55443 vẫn tới. Chưa biết id thật → id tạm "ip:<IP>"; đèn tự báo
// SSDP sau này thì nhận id thật (doc_ssdp). Chưa biết đèn có màu/ct → coi như có cả hai.
bool den_them_ip(const char *ip) {
  IPAddress dc;
  if (!task_h || !dc.fromString(ip)) return false;
  char chuan[16];
  snprintf(chuan, sizeof chuan, "%s", dc.toString().c_str());
  KHOA();
  bool co = false;
  for (int i = 0; i < ds->n; i++) if (!strcmp(ds->d[i].ip, chuan)) co = true;
  if (!co && ds->n < DEN_TOI_DA) {
    Den &d = ds->d[ds->n];
    memset(&d, 0, sizeof d);
    snprintf(d.id, sizeof d.id, "ip:%s", chuan);
    snprintf(d.ip, sizeof d.ip, "%s", chuan);
    snprintf(d.ten, sizeof d.ten, "Đèn %s", chuan);
    d.phong = -1;
    d.ct = 4000;
    d.che_do = 2;
    d.co_mau = d.co_ct = true;
    lan_thu[ds->n] = 0;
    xoa_lenh(ds->n);
    ds->n++;
    ds->phien++;
    doi = true;
    luu_khi_giu();
  }
  MO();
  return !co;
}

void den_xoa(const char *id) {
  if (!task_h) return;
  KHOA();
  if (n_xoa_cho < DEN_TOI_DA) {
    snprintf(xoa_cho[n_xoa_cho], sizeof xoa_cho[0], "%s", id);
    n_xoa_cho = n_xoa_cho + 1;
  }
  MO();
}
