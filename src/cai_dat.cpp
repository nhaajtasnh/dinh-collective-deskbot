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
  cai_dat.quay     = pref.getString("quay", "studio");   // màn QR tại quầy (3.0.0)
  cai_dat.may_in   = pref.getString("may_in", "");       // tự in nhãn vận đơn (3.2.0)
  cai_dat.im_lang  = pref.getBool("mute", false);
  cai_dat.do_sang  = pref.getUChar("bright", 80);
  cai_dat.am_luong = pref.getUChar("vol", cai_dat.im_lang ? 0 : 70);
  cai_dat.n_wifi = 0;
  for (int i = 0; i < WIFI_TOI_DA; i++) {
    char k[4];
    snprintf(k, sizeof k, "w%d", i);
    String t = pref.getString(k, "");
    if (t.isEmpty()) continue;
    snprintf(k, sizeof k, "k%d", i);
    cai_dat.ds_ten[cai_dat.n_wifi] = t;
    cai_dat.ds_mk[cai_dat.n_wifi++] = pref.getString(k, "");
  }
  pref.end();
  // Bản trước 2.2.0 chỉ có một mạng: đưa nó vào danh sách.
  if (!cai_dat.n_wifi && cai_dat.wifi_ten.length()) {
    cai_dat.ds_ten[0] = cai_dat.wifi_ten;
    cai_dat.ds_mk[0] = cai_dat.wifi_mk;
    cai_dat.n_wifi = 1;
  }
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
  pref.putString("quay", cai_dat.quay);
  pref.putString("may_in", cai_dat.may_in);
  pref.putBool("mute", cai_dat.im_lang);
  pref.putUChar("bright", cai_dat.do_sang);
  pref.putUChar("vol", cai_dat.am_luong);
  for (int i = 0; i < WIFI_TOI_DA; i++) {
    char k[4];
    snprintf(k, sizeof k, "w%d", i);
    if (i < cai_dat.n_wifi) pref.putString(k, cai_dat.ds_ten[i]); else pref.remove(k);
    snprintf(k, sizeof k, "k%d", i);
    if (i < cai_dat.n_wifi) pref.putString(k, cai_dat.ds_mk[i]); else pref.remove(k);
  }
  pref.end();
}

// Đưa mạng i lên đầu danh sách và chọn làm mạng chính (chưa lưu).
static void len_dau(int i) {
  String t = cai_dat.ds_ten[i], m = cai_dat.ds_mk[i];
  for (int j = i; j > 0; j--) { cai_dat.ds_ten[j] = cai_dat.ds_ten[j - 1]; cai_dat.ds_mk[j] = cai_dat.ds_mk[j - 1]; }
  cai_dat.ds_ten[0] = t;
  cai_dat.ds_mk[0] = m;
  cai_dat.wifi_ten = t;
  cai_dat.wifi_mk = m;
}

void cai_dat_wifi_them(const String &ten, const String &mk) {
  if (ten.isEmpty()) return;
  int i = 0;
  while (i < cai_dat.n_wifi && cai_dat.ds_ten[i] != ten) i++;
  if (i == cai_dat.n_wifi) {                       // mạng mới: đầy thì bỏ mạng cũ nhất (cuối)
    if (cai_dat.n_wifi < WIFI_TOI_DA) cai_dat.n_wifi++;
    i = cai_dat.n_wifi - 1;
  }
  cai_dat.ds_ten[i] = ten;
  cai_dat.ds_mk[i] = mk;
  len_dau(i);
  cai_dat_luu();
}

void cai_dat_wifi_chon(int i) {
  if (i < 0 || i >= cai_dat.n_wifi) return;
  len_dau(i);
  cai_dat_luu();
}

void cai_dat_wifi_xoa(int i) {
  if (i < 0 || i >= cai_dat.n_wifi || cai_dat.ds_ten[i] == cai_dat.wifi_ten) return;   // không xoá mạng đang dùng
  for (int j = i; j < cai_dat.n_wifi - 1; j++) { cai_dat.ds_ten[j] = cai_dat.ds_ten[j + 1]; cai_dat.ds_mk[j] = cai_dat.ds_mk[j + 1]; }
  cai_dat.n_wifi--;
  cai_dat.ds_ten[cai_dat.n_wifi] = "";
  cai_dat.ds_mk[cai_dat.n_wifi] = "";
  cai_dat_luu();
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
  if (cai_dat.n_wifi > 1) {
    h += F("<p><small>Đã lưu:");
    for (int i = 0; i < cai_dat.n_wifi; i++) h += (i ? ", " : " ") + thoat(cai_dat.ds_ten[i]);
    h += F(". Nhập mạng mới để thêm (tối đa 4), mạng cũ nhất bị bỏ.</small></p>");
  }
  // Mật khẩu Wi-Fi và token KHÔNG BAO GIỜ gửi ngược ra trang (3.1.2): trang này mở được từ
  // Cài đặt › Wi-Fi mà không cần mã, ai đứng trước màn cũng vào được. Để trống = giữ cái đã lưu.
  bool co_token = cai_dat.token.length() > 0;
  h += F("<label>Mật khẩu Wi-Fi</label><input name=pass type=password autocomplete=off placeholder=\"");
  h += cai_dat.wifi_mk.length() ? F("Đã lưu — để trống nếu giữ nguyên") : F("");
  h += F("\"><label>Token màn hình</label><input name=token type=password autocomplete=off ");
  h += co_token ? F("placeholder=\"Đã lưu — để trống nếu giữ nguyên\">") : F("required>");
  h += F("<label>Địa chỉ server</label><input name=server required placeholder=\"https://…\" value=\"");
  h += thoat(cai_dat.server) + "\">";
  if (co_token) h += F("<p><small>Đổi địa chỉ server thì phải nhập lại token.</small></p>");
  h += F("<button>Lưu và khởi động lại</button></form><p><small>Phiên bản " PHIEN_BAN "</small></p>");
  web.send(200, "text/html; charset=utf-8", h);
}

static void luu() {
  String token = web.arg("token");
  token.trim();
  String s = web.arg("server");
  s.trim();
  while (s.endsWith("/")) s.remove(s.length() - 1);
  if (!s.length()) s = SERVER_MAC_DINH;
  // Token đi theo server: đổi server mà giữ token cũ thì bo sẽ gửi token cho máy lạ
  // (người đứng trước màn trỏ bo về server của họ là lấy được token).
  if (token.isEmpty() && (cai_dat.token.isEmpty() || s != cai_dat.server)) {
    web.send(400, "text/html; charset=utf-8",
             "<meta charset=utf-8><h2>Thiếu token</h2><p>Đổi địa chỉ server (hoặc lần cài đầu) thì phải nhập token. "
             "<a href=/>Quay lại</a></p>");
    return;
  }
  if (token.length()) cai_dat.token = token;
  cai_dat.server = s;
  // Để trống mật khẩu với mạng đã lưu = giữ mật khẩu cũ (trang không còn điền sẵn).
  String ten = web.arg("ssid"), mk = web.arg("pass");
  if (mk.isEmpty())
    for (int i = 0; i < cai_dat.n_wifi; i++) if (cai_dat.ds_ten[i] == ten) mk = cai_dat.ds_mk[i];
  cai_dat_wifi_them(ten, mk);   // thêm vào danh sách, chọn làm mạng chính, lưu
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
