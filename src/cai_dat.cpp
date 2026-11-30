// Lưu cài đặt trong NVS (Preferences) và trang web cài đặt lần đầu.
// Token và địa chỉ server KHÔNG nằm trong firmware: nhập qua trang này, lưu trong bo.
#include "cai_dat.h"
#include "cau_hinh.h"
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

CaiDat cai_dat;
static Preferences pref;
static WebServer web(80);
static DNSServer dns;
static bool da_luu = false;

void cai_dat_doc() {
  pref.begin("manhinh", true);
  cai_dat.wifi_ten = pref.getString("ssid", "");
  cai_dat.wifi_mk  = pref.getString("pass", "");
  cai_dat.server   = pref.getString("server", SERVER_MAC_DINH);
  cai_dat.token    = pref.getString("token", "");
  cai_dat.im_lang  = pref.getBool("mute", false);
  cai_dat.do_sang  = pref.getUChar("bright", 80);
  cai_dat.am_luong = pref.getUChar("vol", cai_dat.im_lang ? 0 : 70);
  pref.end();
}

// Mã bí mật sinh ngẫu nhiên MỘT lần rồi lưu trong bo (từ 1.4). Trước đó suy từ MAC,
// nhưng code để công khai thì ai cùng mạng dò được MAC là tính ra mã.
String cai_dat_bi_mat(const char *khoa, int dai, bool chi_so) {
  pref.begin("manhinh", false);
  String v = pref.getString(khoa, "");
  if ((int)v.length() != dai) {
    v = "";
    const char *bang = chi_so ? "0123456789" : "abcdefghjkmnpqrstuvwxyz23456789";
    int n = strlen(bang);
    for (int i = 0; i < dai; i++) v += bang[esp_random() % n];
    pref.putString(khoa, v);
  }
  pref.end();
  return v;
}

void cai_dat_luu() {
  pref.begin("manhinh", false);
  pref.putString("ssid", cai_dat.wifi_ten);
  pref.putString("pass", cai_dat.wifi_mk);
  pref.putString("server", cai_dat.server);
  pref.putString("token", cai_dat.token);
  pref.putBool("mute", cai_dat.im_lang);
  pref.putUChar("bright", cai_dat.do_sang);
  pref.putUChar("vol", cai_dat.am_luong);
  pref.end();
}

void cai_dat_xoa_wifi() {
  cai_dat.wifi_ten = "";
  cai_dat.wifi_mk = "";
  cai_dat_luu();
}

bool cai_dat_du() { return cai_dat.wifi_ten.length() && cai_dat.token.length() && cai_dat.server.length(); }

static String thoat(const String &s) {
  String r;
  for (char c : s) {
    if (c == '<') r += "&lt;"; else if (c == '>') r += "&gt;";
    else if (c == '"') r += "&quot;"; else if (c == '&') r += "&amp;"; else r += c;
  }
  return r;
}

static void trang_chinh() {
  int n = WiFi.scanComplete();
  String ds;
  if (n > 0) {
    for (int i = 0; i < n && i < 20; i++)
      ds += "<option value=\"" + thoat(WiFi.SSID(i)) + "\">";
  }
  String h = F("<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Màn hình tiền về</title><style>body{font-family:system-ui;max-width:420px;margin:24px auto;padding:0 16px;"
    "background:#00382c;color:#fff}input{width:100%;padding:10px;margin:4px 0 14px;border-radius:8px;border:0;font-size:16px;box-sizing:border-box}"
    "button{width:100%;padding:12px;border:0;border-radius:8px;background:#0073ff;color:#fff;font-size:17px}"
    "small{color:#9fd3c2}</style><h2>Cài đặt màn hình tiền về</h2><form method=post action=/luu>"
    "<label>Tên Wi-Fi ở Studio (2.4GHz)</label><input name=ssid list=ds required value=\"");
  h += thoat(cai_dat.wifi_ten) + "\"><datalist id=ds>" + ds + "</datalist>";
  h += F("<label>Mật khẩu Wi-Fi</label><input name=pass type=password value=\"");
  h += thoat(cai_dat.wifi_mk) + "\">";
  h += F("<label>Token màn hình</label><input name=token required value=\"");
  h += thoat(cai_dat.token) + "\">";
  h += F("<label>Địa chỉ server</label><input name=server required placeholder=\"https://…\" value=\"");
  h += thoat(cai_dat.server) + "\">";
  h += F("<button>Lưu và khởi động lại</button></form><p><small>Phiên bản " PHIEN_BAN "</small></p>");
  web.send(200, "text/html; charset=utf-8", h);
}

static void luu() {
  cai_dat.wifi_ten = web.arg("ssid");
  cai_dat.wifi_mk  = web.arg("pass");
  cai_dat.token    = web.arg("token");
  String s = web.arg("server");
  s.trim();
  while (s.endsWith("/")) s.remove(s.length() - 1);
  cai_dat.server = s.length() ? s : String(SERVER_MAC_DINH);
  cai_dat_luu();
  web.send(200, "text/html; charset=utf-8",
           "<meta charset=utf-8><h2>Đã lưu ✓</h2><p>Màn hình đang khởi động lại và vào Wi-Fi Studio.</p>");
  da_luu = true;
}

void cong_cai_dat_mo(String &ten_ap, String &mk_ap) {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char ten[24], mk[16];
  snprintf(ten, sizeof ten, "deskbot-%02X%02X", mac[4], mac[5]);
  // Mật khẩu Wi-Fi cài đặt: ngẫu nhiên, lưu trong bo, hiện trên màn (chỉ người đứng
  // trước bo mới thấy).
  String mk_luu = cai_dat_bi_mat("apmk", 10, false);
  snprintf(mk, sizeof mk, "%s", mk_luu.c_str());
  ten_ap = ten;
  mk_ap = mk;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(ten, mk);
  WiFi.scanNetworks(true);
  dns.start(53, "*", WiFi.softAPIP());
  web.on("/", HTTP_GET, trang_chinh);
  web.on("/luu", HTTP_POST, luu);
  web.onNotFound([] { web.sendHeader("Location", "http://192.168.4.1/"); web.send(302); });
  web.begin();
}

void cong_cai_dat_chay() {
  dns.processNextRequest();
  web.handleClient();
}

bool cong_cai_dat_xong() { return da_luu; }
