#include "thoi_tiet.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

static const char *URL =
    "http://api.open-meteo.com/v1/forecast?latitude=21.03&longitude=105.85"
    "&current=temperature_2m,weather_code,is_day"
    "&daily=weather_code,temperature_2m_max,temperature_2m_min"
    "&timezone=Asia%2FBangkok&forecast_days=8";

static SemaphoreHandle_t khoa;
static MCThoiTiet moi;
static bool co_moi = false;
static char trang_thai[32];
static volatile int loi_cuoi = 0;   // 0 ổn; >0 mã HTTP; <0 lỗi mạng/JSON
static const char *THU[] = {"CN", "T2", "T3", "T4", "T5", "T6", "T7"};

// Mã thời tiết WMO → chữ + icon.
static const char *chu(int m) {
  if (m == 0) return "Trời quang";
  if (m == 1) return "Ít mây";
  if (m == 2) return "Có mây";
  if (m == 3) return "Nhiều mây";
  if (m == 45 || m == 48) return "Sương mù";
  if (m >= 51 && m <= 57) return "Mưa phùn";
  if (m == 65 || m == 82) return "Mưa to";
  if ((m >= 61 && m <= 67) || (m >= 80 && m <= 81)) return "Có mưa";
  if (m >= 95) return "Dông";
  return "Có mây";
}
static IconTT icon(int m, bool ngay) {
  if (m == 0) return ngay ? TT_NANG : TT_TRANG;
  if (m == 1 || m == 2) return ngay ? TT_NANG_MAY : TT_TRANG;
  if (m == 45 || m == 48) return TT_SUONG;
  if ((m >= 51 && m <= 67) || (m >= 80 && m <= 82)) return TT_MUA;
  if (m >= 95) return TT_DONG;
  return TT_MAY;
}

// Thứ trong tuần từ "YYYY-MM-DD" (Zeller rút gọn, 0 = CN).
static int thu(const char *s) {
  int y, m, d;
  if (sscanf(s, "%d-%d-%d", &y, &m, &d) != 3) return 0;
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

static bool hoi() {
  if (WiFi.status() != WL_CONNECTED) { loi_cuoi = -9; return false; }
  WiFiClient c;
  HTTPClient http;
  http.setTimeout(8000);
  http.useHTTP10(true);   // tránh chunked: ArduinoJson đọc thẳng luồng HTTP (2.0.0 kẹt "đang tải")
  if (!http.begin(c, URL)) { loi_cuoi = -1; return false; }
  int ma = http.GET();
  if (ma != 200) { Serial.printf("[thoi-tiet] HTTP %d\n", ma); loi_cuoi = ma; http.end(); return false; }
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, http.getStream());
  http.end();
  if (e) { Serial.printf("[thoi-tiet] JSON %s\n", e.c_str()); loi_cuoi = -2; return false; }
  MCThoiTiet t;
  int ma_nay = doc["current"]["weather_code"] | 3;
  snprintf(trang_thai, sizeof trang_thai, "%s", chu(ma_nay));
  t.trang_thai = trang_thai;
  t.nhiet = lroundf(doc["current"]["temperature_2m"] | 0.0f);
  JsonArray ngay = doc["daily"]["time"], ma_tt = doc["daily"]["weather_code"];
  JsonArray cao = doc["daily"]["temperature_2m_max"], thap = doc["daily"]["temperature_2m_min"];
  if (ngay.size() < 8) { loi_cuoi = -3; return false; }
  t.cao = lroundf(cao[0] | 0.0f);
  t.thap = lroundf(thap[0] | 0.0f);
  for (int i = 0; i < 7; i++) {          // 7 ngày SAU hôm nay
    t.thu[i] = THU[thu(ngay[i + 1] | "")];
    t.icon[i] = icon(ma_tt[i + 1] | 3, true);
    t.nhiet7[i] = lroundf(cao[i + 1] | 0.0f);
  }
  t.co = true;
  xSemaphoreTake(khoa, portMAX_DELAY);
  moi = t; co_moi = true; loi_cuoi = 0;
  xSemaphoreGive(khoa);
  Serial.printf("[thoi-tiet] %s %d°C\n", trang_thai, t.nhiet);
  return true;
}

static void task(void *) {
  for (;;) {
    bool ok = hoi();
    vTaskDelay(pdMS_TO_TICKS(ok ? 30UL * 60 * 1000 : 60UL * 1000));   // lỗi: thử lại sau 1 phút
  }
}

void thoi_tiet_bat_dau() {
  khoa = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(task, "thoi_tiet", 8192, nullptr, 1, nullptr, 1);
}

bool thoi_tiet_lay(MCThoiTiet &out) {
  xSemaphoreTake(khoa, portMAX_DELAY);
  bool c = co_moi;
  if (c) { out = moi; co_moi = false; }
  xSemaphoreGive(khoa);
  return c;
}

int thoi_tiet_loi() { return loi_cuoi; }
