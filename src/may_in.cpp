#include "may_in.h"
#include "cai_dat.h"
#include <WiFi.h>

static SemaphoreHandle_t khoa = xSemaphoreCreateMutex();
static char ip[16] = "";
static volatile bool xin_thu = false;
static char bao[64] = "", lan_cuoi[96] = "";
static bool co_bao = false, bao_ok = false;

void may_in_bat_dau() {
  xSemaphoreTake(khoa, portMAX_DELAY);
  strlcpy(ip, cai_dat.may_in.c_str(), sizeof ip);
  xSemaphoreGive(khoa);
}

bool may_in_co() {
  xSemaphoreTake(khoa, portMAX_DELAY);
  bool c = ip[0] != 0;
  xSemaphoreGive(khoa);
  return c;
}

void may_in_ip(char *out, size_t n) {
  xSemaphoreTake(khoa, portMAX_DELAY);
  strlcpy(out, ip, n);
  xSemaphoreGive(khoa);
}

bool may_in_dat_ip(const String &moi) {
  String s = moi;
  s.trim();
  IPAddress a;
  if (s.length() && (!a.fromString(s) || s.length() >= sizeof ip)) return false;
  xSemaphoreTake(khoa, portMAX_DELAY);
  strlcpy(ip, s.c_str(), sizeof ip);
  xSemaphoreGive(khoa);
  cai_dat.may_in = s;
  cai_dat_luu();
  return true;
}

String may_in_gui(const uint8_t *data, size_t n) {
  char dia_chi[16];
  may_in_ip(dia_chi, sizeof dia_chi);
  if (!dia_chi[0]) return "chưa đặt IP máy in";
  if (WiFi.status() != WL_CONNECTED) return "mất Wi-Fi";
  IPAddress a;
  if (!a.fromString(dia_chi)) return "IP máy in sai dạng";
  NetworkClient c;
  if (!c.connect(a, 9100, 5000)) return "không kết nối được máy in";
  size_t da = 0;
  uint32_t bd = millis();
  while (da < n) {
    size_t k = c.write(data + da, min<size_t>(n - da, 4096));
    if (k == 0) {
      if (!c.connected() || millis() - bd > 30000) { c.stop(); return "máy in ngắt giữa chừng"; }
      delay(10);
      continue;
    }
    da += k;
  }
  c.flush();
  delay(2000);                               // máy in cần kết nối còn mở để nhận hết lệnh
  c.stop();
  return "";
}

void may_in_xin_thu() { xin_thu = true; }
bool may_in_lay_xin_thu() { bool c = xin_thu; xin_thu = false; return c; }

void may_in_ghi_ket_qua(const char *chu, bool ok) {
  xSemaphoreTake(khoa, portMAX_DELAY);
  strlcpy(bao, chu, sizeof bao);
  bao_ok = ok;
  co_bao = true;
  struct tm t;
  char gio[8] = "";
  if (getLocalTime(&t, 0)) strftime(gio, sizeof gio, "%H:%M", &t);
  snprintf(lan_cuoi, sizeof lan_cuoi, "%s %s", gio, chu);
  xSemaphoreGive(khoa);
}

bool may_in_lay_bao(char *out, size_t n, bool *ok) {
  xSemaphoreTake(khoa, portMAX_DELAY);
  bool c = co_bao;
  if (c) { strlcpy(out, bao, n); if (ok) *ok = bao_ok; co_bao = false; }
  xSemaphoreGive(khoa);
  return c;
}

String may_in_lan_cuoi() {
  xSemaphoreTake(khoa, portMAX_DELAY);
  String s = lan_cuoi;
  xSemaphoreGive(khoa);
  return s;
}
