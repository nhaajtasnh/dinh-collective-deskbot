// Hỏi server `GET /man-hinh/tien-ve` (header X-Man-Hinh-Token) trong task nền.
#include "tien_ve.h"
#include "app_du_lieu.h"
#include "esp_heap_caps.h"
#include "cai_dat.h"
#include "cau_hinh.h"
#include "may_in.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <ArduinoJson.h>

static SemaphoreHandle_t khoa;
static SemaphoreHandle_t khoa_tls = xSemaphoreCreateMutex();
void tls_khoa() { xSemaphoreTake(khoa_tls, portMAX_DELAY); }
void tls_mo() { xSemaphoreGive(khoa_tls); }
static TrangThai moi;
static bool co_moi = false;
static int loi = 0, loi_lien_tiep = 0;
static volatile uint32_t nhip = 0;
uint32_t tien_ve_nhip() { return nhip; }

// Một kết nối HTTPS giữ lại giữa các lần hỏi (keep-alive). Trước 1.9.3 mỗi 4 giây mở
// kết nối + bắt tay TLS mới; có lần bắt tay/đọc chiếm CPU0 > 5 giây → watchdog khởi động lại
// bo (log 30/11 22:44: "CPU 0: tien_ve"). Giữ kết nối thì bắt tay chỉ còn lúc đầu / khi
// server đóng. Kiểm chứng chỉ bằng bộ CA Mozilla của framework (trước đây setInsecure).
static NetworkClientSecure tls;
static HTTPClient http;
static bool tls_san = false;

void tien_ve_dong_ket_noi() {   // gọi khi ĐANG giữ tls_khoa (vd. trước khi tải bản mới, cần RAM)
  http.end();
  tls.stop();
}

static void chep(char *dst, size_t n, const char *src);

static char chan_doan[160] = "";
void tien_ve_dat_chan_doan(const char *kd) { chep(chan_doan, sizeof chan_doan, kd); }

// "&kd=…&up=<phút chạy>&ram=<KB RAM trong trống>&ramn=<thấp nhất từ lúc bật>&lon=<khối lớn nhất>
// &ps=<KB PSRAM trống>&st=<byte stack tien_ve chưa dùng tới>" — xem RAM có rò dần không.
static String tham_so_chan_doan() {
  char s[200];
  snprintf(s, sizeof s, "%s&up=%lu&ram=%u&ramn=%u&lon=%u&ps=%u&st=%u", chan_doan,
           (unsigned long)(millis() / 60000),
           (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
           (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024),
           (unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024),
           (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024),
           (unsigned)uxTaskGetStackHighWaterMark(nullptr));
  return s;
}

// Bắt tay TLS mặc định chờ tới 120 giây (NetworkClientSecure) — quá ngưỡng "task tiền về đứng
// > 2 phút" của loop() nên một lần bắt tay kẹt (Wi-Fi chập chờn) là bo tự khởi động lại.
static void dat_tls() {
  if (tls_san) return;
  tls.useBuiltinCACertBundle();
  tls.setHandshakeTimeout(20);   // giây
  tls_san = true;
}

static int hoi(TrangThai &tt) {
  if (WiFi.status() != WL_CONNECTED) return -1;
  dat_tls();
  http.setTimeout(8000);
  http.setReuse(true);
  // ?ra=1: kèm cả khoản tiền ra (2.3.0, sidebot 01/12). Sidebot cũ bỏ qua tham số → chỉ tiền vào.
  // &quay=: màn QR tại quầy (3.0.0) — quầy chọn ở Cài đặt › Quầy (id chỉ có chữ/số/gạch).
  // &in=1: tự in nhãn vận đơn (3.2.0) — chỉ bo đã đặt IP máy in mới nhận việc in.
  if (!http.begin(tls, cai_dat.server + "/man-hinh/tien-ve?ra=1&quay=" + cai_dat.quay +
                           (may_in_co() ? "&in=1" : "") + tham_so_chan_doan())) return -2;
  http.addHeader("X-Man-Hinh-Token", cai_dat.token);
  int code = http.GET();
  if (code != 200) {
    http.end();
    if (code < 0) tls.stop();          // lỗi mạng: lần sau mở kết nối mới
    return code > 0 ? code : -3;
  }

  // getString() chứ không đọc stream: nó tự gỡ chunked encoding nếu proxy dùng.
  String body = http.getString();
  http.end();
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, body);
  if (e) return -4;

  tt.phien = doc["phien"] | "";
  tt.moi_nhat = doc["moi_nhat"] | 0;
  tt.bay_gio = doc["bay_gio"] | "";
  tt.hom_nay = doc["hom_nay"] | "";
  tt.tong_hom_nay = doc["tong_hom_nay"] | (int64_t)0;
  tt.so_luot = doc["so_luot_hom_nay"] | 0;
  tt.tong_ra = doc["tong_ra_hom_nay"] | (int64_t)0;
  tt.so_luot_ra = doc["so_luot_ra_hom_nay"] | 0;
  tt.tong_co_the_thieu = doc["tong_co_the_thieu"] | false;
  tt.ht_mau = doc["he_thong"]["mau"] | "";
  tt.ht_chu = doc["he_thong"]["chu"] | "";
  tt.n = 0;
  for (JsonObject g : doc["giao_dich"].as<JsonArray>()) {
    if (tt.n >= 12) break;
    GiaoDich &d = tt.gd[tt.n++];
    d.seq = g["seq"] | 0;
    d.id = g["id"] | "";
    d.so_tien = g["so_tien"] | (int64_t)0;
    d.noi_dung = g["noi_dung"] | "";
    d.nguoi_gui = g["nguoi_gui"] | "";
    d.quy = g["quy"] | "";
    d.gio = g["gio"] | "";
    d.noi_bo = g["noi_bo"] | false;
  }
  tt.co_quay = doc["quay"].is<JsonObject>();
  tt.n_quay = 0;
  if (tt.co_quay) {
    chep(tt.quay_id, sizeof tt.quay_id, doc["quay"]["id"] | "");
    chep(tt.quay_ten, sizeof tt.quay_ten, doc["quay"]["ten"] | "");
    for (JsonObject q : doc["quay"]["ds"].as<JsonArray>()) {
      if (tt.n_quay >= 6) break;
      chep(tt.quay_ds[tt.n_quay].id, sizeof tt.quay_ds[0].id, q["id"] | "");
      chep(tt.quay_ds[tt.n_quay].ten, sizeof tt.quay_ds[0].ten, q["ten"] | "");
      tt.n_quay++;
    }
  }
  memset(&tt.qr, 0, sizeof tt.qr);
  if (doc["qr"].is<JsonObject>()) {
    JsonObject q = doc["qr"];
    chep(tt.qr.ma, sizeof tt.qr.ma, q["ma"] | "");
    tt.qr.tong = q["tong"] | (int64_t)0;
    chep(tt.qr.payload, sizeof tt.qr.payload, q["payload"] | "");
    chep(tt.qr.tk, sizeof tt.qr.tk, q["tk"] | "");
    chep(tt.qr.chu_tk, sizeof tt.qr.chu_tk, q["chu_tk"] | "");
    chep(tt.qr.trang_thai, sizeof tt.qr.trang_thai, q["trang_thai"] | "");
    tt.qr.logo = q["logo"] | false;
    tt.qr.tien_mat = q["tien_mat"] | false;
    tt.qr.con_giay = q["con_giay"] | 0;
  }
  if (doc["in"].is<JsonObject>()) {
    chep(tt.in_id, sizeof tt.in_id, doc["in"]["id"] | "");
    chep(tt.in_ma, sizeof tt.in_ma, doc["in"]["ma"] | "");
    tt.in_byte = doc["in"]["byte"] | 0;
  }
  return 0;
}

// ── Tự in nhãn vận đơn (3.2.0, 28/12/2026) ───────────────────────────────────
// Lượt hỏi trả khoá `in` → tải lệnh TSPL (`GET /man-hinh/in/<id>`, cùng phiên TLS giữ sẵn —
// không mở phiên thứ hai) vào PSRAM → chép sang máy in <ip>:9100 (TCP thường, không cần
// tls_khoa) → báo `POST /man-hinh/in/<id>/xong`. Hỏng ở đâu cũng báo `ok:false`; sidebot đưa lại
// sau 60 s, hỏng 3 lần thì thôi và báo #bot-status.
#define IN_TOI_DA (640 * 1024)        // 4 tờ × 120 KB + phần lệnh, dư
static char da_in_id[16] = "";        // in xong mà báo lỗi mạng → lượt sau chỉ báo lại, không in lại

static int tai_lenh_in(const char *id, uint8_t *b, uint32_t n) {
  if (WiFi.status() != WL_CONNECTED) return -1;
  dat_tls();
  http.setTimeout(15000);
  http.setReuse(true);
  if (!http.begin(tls, cai_dat.server + "/man-hinh/in/" + id)) return -2;
  http.addHeader("X-Man-Hinh-Token", cai_dat.token);
  int code = http.GET();
  if (code < 0) { http.end(); tls.stop(); return -3; }
  if (code != 200 || http.getSize() != (int)n) { http.getString(); http.end(); return code == 200 ? -5 : code; }
  NetworkClient *st = http.getStreamPtr();
  uint32_t co = 0, bd = millis();
  while (co < n && millis() - bd < 30000) {
    nhip = millis();
    int k = st->available();
    if (k <= 0) { if (!http.connected()) break; delay(5); continue; }
    co += st->readBytes(b + co, min<uint32_t>(n - co, (uint32_t)k));
  }
  http.end();
  if (co != n) { tls.stop(); return -6; }
  return 0;
}

static void bao_in_xong(const char *id, bool ok, const String &loi) {
  if (WiFi.status() != WL_CONNECTED) return;
  dat_tls();
  http.setTimeout(8000);
  http.setReuse(true);
  if (!http.begin(tls, cai_dat.server + "/man-hinh/in/" + id + "/xong")) return;
  http.addHeader("X-Man-Hinh-Token", cai_dat.token);
  http.addHeader("Content-Type", "application/json");
  JsonDocument d;
  d["ok"] = ok;
  if (!ok) d["loi"] = loi;
  String body;
  serializeJson(d, body);
  int code = http.POST(body);
  if (code < 0) { http.end(); tls.stop(); return; }
  http.getString();
  http.end();
}

static void in_nhan(const TrangThai &tt) {
  char b_chu[64];
  if (strcmp(da_in_id, tt.in_id) == 0) {             // đã in rồi, chỉ là lần báo trước hỏng
    tls_khoa(); bao_in_xong(tt.in_id, true, ""); tls_mo();
    return;
  }
  String loi;
  if (tt.in_byte == 0 || tt.in_byte > IN_TOI_DA) loi = "lệnh in cỡ lạ";
  uint8_t *b = loi.isEmpty() ? (uint8_t *)heap_caps_malloc(tt.in_byte, MALLOC_CAP_SPIRAM) : nullptr;
  if (loi.isEmpty() && !b) loi = "hết PSRAM";
  if (loi.isEmpty()) {
    tls_khoa();
    int r = tai_lenh_in(tt.in_id, b, tt.in_byte);
    tls_mo();
    if (r == 404) { heap_caps_free(b); return; }      // việc đã bị thay / huỷ: thôi
    if (r != 0) loi = "tải lệnh in lỗi " + String(r);
    else loi = may_in_gui(b, tt.in_byte);
    nhip = millis();
  }
  if (b) heap_caps_free(b);
  bool ok = loi.isEmpty();
  if (ok) strlcpy(da_in_id, tt.in_id, sizeof da_in_id);
  tls_khoa();
  bao_in_xong(tt.in_id, ok, loi);
  tls_mo();
  if (ok) snprintf(b_chu, sizeof b_chu, "Đã in tem %s", tt.in_ma);
  else snprintf(b_chu, sizeof b_chu, "Chưa in được tem %s: %s", tt.in_ma, loi.c_str());
  may_in_ghi_ket_qua(b_chu, ok);
}

static void in_thu() {
  struct tm t;
  char gio[24] = "--:--";
  if (getLocalTime(&t, 0)) strftime(gio, sizeof gio, "%H:%M %d/%m/%Y", &t);
  char lenh[320];
  int n = snprintf(lenh, sizeof lenh,
                   "SIZE 100 mm,150 mm\r\nGAP 2 mm,0\r\nDIRECTION 1\r\nCLS\r\n"
                   "TEXT 60,80,\"4\",0,1,1,\"DESKBOT IN THU\"\r\n"
                   "TEXT 60,160,\"3\",0,1,1,\"%s\"\r\nBOX 40,40,760,240,4\r\nPRINT 1\r\n", gio);
  String loi = may_in_gui((const uint8_t *)lenh, (size_t)n);
  may_in_ghi_ket_qua(loi.isEmpty() ? "Đã in thử" : ("In thử lỗi: " + loi).c_str(), loi.isEmpty());
}

// ── App Quỹ / Đơn hàng / Hoá đơn (2.1.0) ─────────────────────────────────────
// JsonDocument cấp phát trong PSRAM: RAM trong để dành cho Mbed TLS.
struct PsAlloc : ArduinoJson::Allocator {
  void *allocate(size_t n) override { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM); }
  void deallocate(void *p) override { heap_caps_free(p); }
  void *reallocate(void *p, size_t n) override { return heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM); }
};
static PsAlloc ps_alloc;

static char app_ten[40], app_pin[8];   // "gd-<id Casso>" (2.4.0) dài hơn tên app
static bool app_cho = false, app_co_kq = false;
static KetQuaApp *kq_task, *kq_xong;      // PSRAM
static TaskHandle_t task_h;

// Chép chuỗi, cắt gọn không làm gãy một ký tự UTF-8 (gãy thì LVGL vẽ ô trống).
static void chep(char *dst, size_t n, const char *src) {
  if (!src) src = "";
  size_t k = strlcpy(dst, src, n);
  if (k < n) return;
  size_t i = n - 1;
  while (i > 0 && ((uint8_t)dst[i] & 0xC0) == 0x80) i--;   // lùi về đầu ký tự đang dở
  dst[i] = 0;
}

static void hoi_app(const char *ten, const char *pin, KetQuaApp &kq) {
  memset(&kq, 0, sizeof kq);
  chep(kq.ten, sizeof kq.ten, ten);
  if (WiFi.status() != WL_CONNECTED) { kq.ma = -1; return; }
  dat_tls();
  http.setTimeout(15000);
  http.setReuse(true);
  if (!http.begin(tls, cai_dat.server + "/man-hinh/app/" + ten)) { kq.ma = -2; return; }
  http.addHeader("X-Man-Hinh-Token", cai_dat.token);
  if (pin && pin[0]) http.addHeader("X-Man-Hinh-Pin", pin);
  int code = http.GET();
  if (code < 0) { http.end(); tls.stop(); kq.ma = -3; return; }
  String body = http.getString();          // đọc cả khi 403/429: trong đó có số lần còn lại
  http.end();
  kq.ma = code;
  JsonDocument doc(&ps_alloc);
  if (deserializeJson(doc, body)) { if (code == 200) kq.ma = -4; return; }
  kq.con = doc["con"] | 0;
  kq.khoa_giay = doc["khoa_giay"] | 0;
  if (code != 200) return;
  kq.dang_tinh = doc["dang_tinh"] | false;
  chep(kq.tieu_de, sizeof kq.tieu_de, doc["tieu_de"] | "");
  chep(kq.kieu, sizeof kq.kieu, doc["kieu"] | "");
  chep(kq.cap_nhat, sizeof kq.cap_nhat, doc["cap_nhat"] | "");
  chep(kq.trong, sizeof kq.trong, doc["trong"] | "");
  chep(kq.loi, sizeof kq.loi, doc["loi"] | "");
  for (JsonObject o : doc["o"].as<JsonArray>()) {
    if (kq.n_o >= APP_O) break;
    AppO &x = kq.o[kq.n_o++];
    chep(x.nhan, sizeof x.nhan, o["nhan"] | "");
    chep(x.gia_tri, sizeof x.gia_tri, o["gia_tri"] | "");
    chep(x.mau, sizeof x.mau, o["mau"] | "");
  }
  for (JsonObject d : doc["dong"].as<JsonArray>()) {
    if (kq.n_dong >= APP_DONG) break;
    AppDong &x = kq.dong[kq.n_dong++];
    chep(x.chinh, sizeof x.chinh, d["chinh"] | "");
    chep(x.phu, sizeof x.phu, d["phu"] | "");
    chep(x.so, sizeof x.so, d["so"] | "");
    chep(x.tag, sizeof x.tag, d["tag"] | "");
    chep(x.mau, sizeof x.mau, d["mau"] | "");
    x.muc = d["muc"] | false;
    x.phai = strcmp(d["cot"] | "", "phai") == 0;
    x.dai = d["dai"] | false;
    x.day = d["day"] | false;
    x.dam = d["dam"] | false;
  }
}

void app_hoi(const char *ten, const char *pin) {
  xSemaphoreTake(khoa, portMAX_DELAY);
  chep(app_ten, sizeof app_ten, ten);
  chep(app_pin, sizeof app_pin, pin);
  app_cho = true;
  app_co_kq = false;                       // bỏ kết quả cũ chưa đọc của app trước
  xSemaphoreGive(khoa);
  if (task_h) xTaskNotifyGive(task_h);
}

bool app_lay(KetQuaApp *out) {
  xSemaphoreTake(khoa, portMAX_DELAY);
  bool c = app_co_kq;
  if (c) { memcpy(out, kq_xong, sizeof(KetQuaApp)); app_co_kq = false; }
  xSemaphoreGive(khoa);
  return c;
}

static void task(void *) {
  uint32_t lan_hoi = 0, cho = 0;
  for (;;) {
    nhip = millis();
    // Lượt hỏi app (người vừa bấm) đi trước, rồi mới tới lượt hỏi tiền về định kỳ.
    xSemaphoreTake(khoa, portMAX_DELAY);
    bool co_app = app_cho;
    char ten[40], pin[8];
    if (co_app) { memcpy(ten, app_ten, sizeof ten); memcpy(pin, app_pin, sizeof pin); app_cho = false; }
    xSemaphoreGive(khoa);
    if (co_app && kq_task) {
      tls_khoa();
      hoi_app(ten, pin, *kq_task);
      tls_mo();
      xSemaphoreTake(khoa, portMAX_DELAY);
      // Trong lúc hỏi mà người đã mở app khác thì kết quả này bỏ.
      if (!app_cho && strcmp(app_ten, ten) == 0) { memcpy(kq_xong, kq_task, sizeof(KetQuaApp)); app_co_kq = true; }
      xSemaphoreGive(khoa);
      memset(pin, 0, sizeof pin);
    }

    if (may_in_lay_xin_thu()) in_thu();

    if (millis() - lan_hoi >= cho) {
      TrangThai tt;
      tls_khoa();
      int r = hoi(tt);
      tls_mo();
      xSemaphoreTake(khoa, portMAX_DELAY);
      loi = r;
      if (r == 0) { moi = tt; co_moi = true; loi_lien_tiep = 0; }
      else loi_lien_tiep++;
      xSemaphoreGive(khoa);
      if (r == 0 && tt.in_id[0] && may_in_co()) in_nhan(tt);
      // Lỗi liên tiếp thì giãn dần (tối đa 30 s) để server đang khởi động không bị dồn.
      cho = r == 0 ? HOI_MOI_MS : min<uint32_t>(HOI_MOI_MS * (1 + loi_lien_tiep), 30000);
      lan_hoi = millis();
    }
    uint32_t da = millis() - lan_hoi;
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(da >= cho ? 1 : cho - da));   // app_hoi() đánh thức sớm
  }
}

void tien_ve_bat_dau() {
  khoa = xSemaphoreCreateMutex();
  // Chạy trên CPU1 (1.9.4). Watchdog chỉ canh IDLE của CPU0; 1.9.3 để task ở CPU0 ưu tiên 0
  // vẫn bị bắn khi một lần bắt tay TLS chiếm CPU0 quá 5 s. Ở CPU1 cùng ưu tiên 1 với loop()
  // (loop có delay nên hai bên chia lượt), mạng/lwIP vẫn ở CPU0.
  kq_task = (KetQuaApp *)heap_caps_calloc(1, sizeof(KetQuaApp), MALLOC_CAP_SPIRAM);
  kq_xong = (KetQuaApp *)heap_caps_calloc(1, sizeof(KetQuaApp), MALLOC_CAP_SPIRAM);
  xTaskCreatePinnedToCore(task, "tien_ve", 12288, nullptr, 1, &task_h, 1);
}

bool tien_ve_lay(TrangThai &out) {
  xSemaphoreTake(khoa, portMAX_DELAY);
  bool c = co_moi;
  if (c) { out = moi; co_moi = false; }
  xSemaphoreGive(khoa);
  return c;
}

int tien_ve_loi(int *lien_tiep) {
  xSemaphoreTake(khoa, portMAX_DELAY);
  int r = loi;
  if (lien_tiep) *lien_tiep = loi_lien_tiep;
  xSemaphoreGive(khoa);
  return r;
}
