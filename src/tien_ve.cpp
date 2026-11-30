// Hỏi server `GET /man-hinh/tien-ve` (header X-Man-Hinh-Token) trong task nền.
#include "tien_ve.h"
#include "cai_dat.h"
#include "cau_hinh.h"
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

static int hoi(TrangThai &tt) {
  if (WiFi.status() != WL_CONNECTED) return -1;
  if (!tls_san) { tls.useBuiltinCACertBundle(); tls_san = true; }
  http.setTimeout(8000);
  http.setReuse(true);
  if (!http.begin(tls, cai_dat.server + "/man-hinh/tien-ve")) return -2;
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
  tt.tong_co_the_thieu = doc["tong_co_the_thieu"] | false;
  tt.n = 0;
  for (JsonObject g : doc["giao_dich"].as<JsonArray>()) {
    if (tt.n >= 12) break;
    GiaoDich &d = tt.gd[tt.n++];
    d.seq = g["seq"] | 0;
    d.so_tien = g["so_tien"] | (int64_t)0;
    d.noi_dung = g["noi_dung"] | "";
    d.nguoi_gui = g["nguoi_gui"] | "";
    d.quy = g["quy"] | "";
    d.gio = g["gio"] | "";
    d.noi_bo = g["noi_bo"] | false;
  }
  return 0;
}

static void task(void *) {
  for (;;) {
    TrangThai tt;
    tls_khoa();
    int r = hoi(tt);
    tls_mo();
    xSemaphoreTake(khoa, portMAX_DELAY);
    loi = r;
    if (r == 0) { moi = tt; co_moi = true; loi_lien_tiep = 0; }
    else loi_lien_tiep++;
    xSemaphoreGive(khoa);
    // Lỗi liên tiếp thì giãn dần (tối đa 30 s) để server đang khởi động không bị dồn.
    uint32_t cho = r == 0 ? HOI_MOI_MS : min<uint32_t>(HOI_MOI_MS * (1 + loi_lien_tiep), 30000);
    vTaskDelay(pdMS_TO_TICKS(cho));
  }
}

void tien_ve_bat_dau() {
  khoa = xSemaphoreCreateMutex();
  // Chạy trên CPU1 (1.9.4). Watchdog chỉ canh IDLE của CPU0; 1.9.3 để task ở CPU0 ưu tiên 0
  // vẫn bị bắn khi một lần bắt tay TLS chiếm CPU0 quá 5 s. Ở CPU1 cùng ưu tiên 1 với loop()
  // (loop có delay nên hai bên chia lượt), mạng/lwIP vẫn ở CPU0.
  xTaskCreatePinnedToCore(task, "tien_ve", 12288, nullptr, 1, nullptr, 1);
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
