#include "chup_man.h"
#include "cau_hinh.h"
#include "cai_dat.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <lvgl.h>
#include "esp_heap_caps.h"
#include "den.h"
#include "may_in.h"

static WebServer web(80);
static bool dang_chay = false;
static char ma[12] = "";
static uint8_t *anh = nullptr;              // 480×320 RGB565 trong PSRAM, xin một lần
static lv_draw_buf_t buf_anh;

static const char *lay_ma() {
  if (!ma[0]) snprintf(ma, sizeof ma, "%s", cai_dat_bi_mat("pin", 4, true).c_str());
  return ma;
}

// Mã 4 số dễ gõ nên phải chặn đoán mò: sai 5 lần liền thì khoá 1 phút.
static int sai_lien = 0;
static uint32_t khoa_den = 0;

static void form_ma(const char *bao) {
  String h = F("<!doctype html><html lang=vi><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'><title>Màn tiền về</title>"
    "<style>body{margin:0;padding:24px;font:16px/1.5 -apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;color:#37352f}"
    "input{font:600 24px/1 inherit;width:6em;padding:8px;border:1px solid rgba(55,53,47,.16);border-radius:6px;letter-spacing:.2em}"
    "button{font:600 15px/1 inherit;padding:12px 16px;border-radius:6px;border:0;background:#1f74c9;color:#fff;margin-left:8px}"
    "p{color:#6f6e69}</style><h1>Màn tiền về · Studio</h1>"
    "<p>Nhập mã 4 số ghi ở bảng Thông tin trên màn (chạm vào màn để mở).</p>"
    "<form><input name=k inputmode=numeric maxlength=4 autofocus><button>Xem màn</button></form><p>");
  h += bao;
  h += F("</p></html>");
  web.send(200, "text/html; charset=utf-8", h);
}

static bool dung_ma() {
  if (khoa_den && (int32_t)(millis() - khoa_den) < 0) {
    web.send(429, "text/plain; charset=utf-8", "Sai mã nhiều lần, thử lại sau 1 phút.");
    return false;
  }
  if (web.arg("k") == lay_ma()) { sai_lien = 0; return true; }
  if (web.hasArg("k") && ++sai_lien >= 5) { sai_lien = 0; khoa_den = millis() + 60000; }
  return false;
}

static void trang() {
  if (!dung_ma()) { form_ma(web.hasArg("k") ? "Sai mã." : ""); return; }
  String k = lay_ma();
  String h = F("<!doctype html><html lang=vi><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'><title>Màn tiền về</title>"
    "<style>body{margin:0;padding:24px;font:16px/1.5 -apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;"
    "color:#37352f;background:#fff}h1{font-size:24px;margin:0 0 16px}"
    "img{display:block;width:100%;max-width:960px;border:1px solid rgba(55,53,47,.16);border-radius:6px;"
    "image-rendering:pixelated}.nut{display:inline-flex;gap:8px;margin:16px 0}"
    "button,a.b{font:600 15px/1 inherit;padding:10px 14px;border-radius:6px;border:1px solid rgba(55,53,47,.16);"
    "background:#fff;color:#37352f;text-decoration:none;cursor:pointer}a.b{background:#1f74c9;color:#fff;border:0}"
    "p{color:#6f6e69;font-size:14px}</style>"
    "<h1>Màn tiền về · Studio</h1><img id=a alt='Màn hình hiện tại'>"
    "<div class=nut><button onclick=chup()>Chụp lại</button><a class=b id=t download>Tải PNG</a></div>"
    "<p>Ảnh là đúng những gì màn đang hiện, 480×320.</p><script>const K='");
  h += k;
  h += F("';function chup(){const i=document.getElementById('a');i.onload=()=>{const c=document.createElement('canvas');"
    "c.width=i.naturalWidth;c.height=i.naturalHeight;c.getContext('2d').drawImage(i,0,0);"
    "const d=new Date(),p=n=>String(n).padStart(2,'0');const t=document.getElementById('t');"
    "t.href=c.toDataURL('image/png');t.download='deskbot-'+d.getFullYear()+p(d.getMonth()+1)+p(d.getDate())+'-'+p(d.getHours())+p(d.getMinutes())+p(d.getSeconds())+'.png'};"
    "i.src='/anh.bmp?k='+K+'&t='+Date.now()}chup()</script></html>");
  web.send(200, "text/html; charset=utf-8", h);
}

static void gui_bmp() {
  if (!dung_ma()) { web.send(403, "text/plain", "Sai ma"); return; }
  const int W = UI_W, H = UI_H;
  if (!anh) anh = (uint8_t *)heap_caps_malloc(W * H * 2, MALLOC_CAP_SPIRAM);
  if (!anh) { web.send(500, "text/plain", "Hết bộ nhớ"); return; }
  lv_draw_buf_init(&buf_anh, W, H, LV_COLOR_FORMAT_RGB565, W * 2, anh, W * H * 2);
  if (lv_snapshot_take_to_draw_buf(lv_screen_active(), LV_COLOR_FORMAT_RGB565, &buf_anh) != LV_RESULT_OK) {
    web.send(500, "text/plain", "Chụp lỗi"); return;
  }
  // BMP 16-bit (BI_BITFIELDS 565), từ trên xuống (chiều cao âm).
  const uint32_t data = W * H * 2, off = 14 + 40 + 12, tong = off + data;
  uint8_t hd[66] = {0};
  auto u32 = [&](int i, uint32_t v) { hd[i] = v; hd[i + 1] = v >> 8; hd[i + 2] = v >> 16; hd[i + 3] = v >> 24; };
  hd[0] = 'B'; hd[1] = 'M'; u32(2, tong); u32(10, off);
  u32(14, 40); u32(18, W); u32(22, (uint32_t)(-H)); hd[26] = 1; hd[28] = 16; u32(30, 3); u32(34, data);
  u32(54, 0xF800); u32(58, 0x07E0); u32(62, 0x001F);
  web.setContentLength(tong);
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "image/bmp", "");
  web.sendContent((const char *)hd, sizeof hd);
  const uint8_t *p = (const uint8_t *)buf_anh.data;
  for (uint32_t i = 0; i < data; i += 4096) web.sendContent((const char *)p + i, min<uint32_t>(4096, data - i));
}

// ── Trang /den (2.3.0): đặt tên đèn + xếp phòng, nút Nháy để biết đèn nào là đèn nào ──
static String thoat(const char *s) {
  String r;
  for (; *s; s++) {
    if (*s == '<') r += "&lt;"; else if (*s == '>') r += "&gt;";
    else if (*s == '"') r += "&quot;"; else if (*s == '&') r += "&amp;"; else r += *s;
  }
  return r;
}

static DsDen *web_ds;             // PSRAM

static void trang_den() {
  if (!dung_ma()) { form_ma(web.hasArg("k") ? "Sai mã." : ""); return; }
  den_giu();                      // giữ task đèn chạy (dò + nối) trong lúc đang chỉnh
  if (!web_ds) web_ds = (DsDen *)heap_caps_calloc(1, sizeof(DsDen), MALLOC_CAP_SPIRAM);
  if (!web_ds) { web.send(500, "text/plain", "Hết bộ nhớ"); return; }
  den_doc(*web_ds);
  const DsDen &d = *web_ds;
  String k = lay_ma();
  String h = F("<!doctype html><html lang=vi><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'><title>Đèn · deskbot</title>");
  if (d.dang_quet || d.n == 0) h += F("<meta http-equiv=refresh content=4>");
  h += F("<style>body{margin:0;padding:24px;font:16px/1.5 -apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;"
    "color:#37352f;max-width:640px}h1{font-size:24px;margin:0 0 4px}h2{font-size:16px;margin:24px 0 8px}"
    "p{color:#6f6e69;font-size:14px;margin:4px 0}textarea,input,select{font:inherit;padding:8px;"
    "border:1px solid rgba(55,53,47,.16);border-radius:6px;box-sizing:border-box}textarea{width:100%;height:9em}"
    ".den{display:grid;grid-template-columns:1fr 1fr auto;gap:8px;align-items:center;padding:10px 0;"
    "border-top:1px solid rgba(55,53,47,.09)}.den small{grid-column:1/-1;color:#9b9a97;font-size:12px}"
    "button{font:600 15px/1 inherit;padding:10px 14px;border-radius:6px;border:1px solid rgba(55,53,47,.16);"
    "background:#fff;color:#37352f;cursor:pointer}button.c{background:#1f74c9;color:#fff;border:0;margin-top:16px}"
    ".ok{color:#3a7553}</style><h1>Đèn · deskbot</h1>"
    "<p>Đặt tên đèn và xếp phòng; màn Đèn trên deskbot hiện theo đúng thứ tự phòng ở đây. "
    "Bấm Nháy để đèn ngoài đời nháy lên, biết đèn nào là đèn nào. Một đèn nhiều bóng (như Office "
    "Light 2 bóng): đặt các bóng CÙNG tên, CÙNG phòng thì màn gộp thành một ô.</p>");
  if (web.hasArg("ok")) h += F("<p class=ok>Đã lưu.</p>");
  h += F("<form method=post action=/den/luu><input type=hidden name=k value=");
  h += k;
  h += F("><h2>Phòng (mỗi dòng một phòng, theo thứ tự hiện)</h2><textarea name=phong>");
  for (int i = 0; i < d.n_phong; i++) { h += thoat(d.phong[i]); h += '\n'; }
  h += F("</textarea><p>Thêm/đổi phòng thì bấm Lưu trước, rồi mới chọn phòng cho đèn.</p><h2>Đèn</h2>");
  if (!d.n) h += d.dang_quet || d.tinh == DEN_DANG_TIM ? F("<p>Đang dò đèn trong mạng…</p>")
                 : F("<p>Chưa thấy đèn nào. Đèn phải cùng Wi-Fi với deskbot và đã bật LAN Control.</p>");
  for (int i = 0; i < d.n; i++) {
    const Den &e = d.d[i];
    h += F("<div class=den><input name='t_");
    h += e.id; h += F("' value=\""); h += thoat(e.ten); h += F("\"><select name='p_");
    h += e.id; h += F("'><option value=''>Chưa xếp phòng</option>");
    for (int p = 0; p < d.n_phong; p++) {
      h += F("<option"); if (e.phong == p) h += F(" selected"); h += '>'; h += thoat(d.phong[p]); h += F("</option>");
    }
    h += F("</select><button type=button onclick=\"fetch('/den/nhay?k=");
    h += k; h += F("&id="); h += e.id; h += F("')\">Nháy</button><small>");
    h += e.ip; if (e.model[0]) { h += F(" · "); h += thoat(e.model); }
    if (!strncmp(e.id, "ip:", 3)) h += F(" · thêm theo IP");
    h += e.noi ? (e.bat ? F(" · đang bật") : F(" · đang tắt")) : F(" · chưa nối được");
    h += F(" · <label><input type=checkbox name='x_"); h += e.id; h += F("'> xoá</label></small></div>");
  }
  h += F("<h2>Thiếu đèn?</h2><p>Mỗi đèn phải bật LAN Control riêng trong app Yeelight (đèn › Cài đặt › "
    "LAN Control), có điện, và cùng Wi-Fi với deskbot. Vẫn không thấy thì nhập IP của đèn (app Yeelight › "
    "đèn › Thông tin thiết bị, hoặc danh sách thiết bị trên router):</p>"
    "<input name=ip_moi placeholder='192.168.1.23' inputmode=decimal style='width:100%'>"
    "<button class=c>Lưu</button></form></html>");
  web.send(200, "text/html; charset=utf-8", h);
}

static void luu_den() {
  if (!dung_ma()) { web.send(403, "text/plain", "Sai ma"); return; }
  if (!web_ds) web_ds = (DsDen *)heap_caps_calloc(1, sizeof(DsDen), MALLOC_CAP_SPIRAM);
  if (!web_ds) { web.send(500, "text/plain", "Hết bộ nhớ"); return; }
  String ph = web.arg("phong");
  ph.replace("\r", "");
  den_dat_phong(ph);
  den_doc(*web_ds);
  // Ô chọn phòng gửi TÊN phòng (khỏi lệch khi vừa sửa danh sách phòng).
  for (int i = 0; i < web.args(); i++) {
    String a = web.argName(i);
    if (!a.startsWith("t_")) continue;
    String id = a.substring(2), ten_phong = web.arg("p_" + id);
    int p = -1;
    for (int j = 0; j < web_ds->n_phong; j++) if (ten_phong == web_ds->phong[j]) p = j;
    den_dat_den(id.c_str(), web.arg(i), p);
  }
  for (int i = 0; i < web.args(); i++)
    if (web.argName(i).startsWith("x_")) den_xoa(web.argName(i).substring(2).c_str());
  String ip = web.arg("ip_moi");
  ip.trim();
  if (ip.length()) den_them_ip(ip.c_str());
  den_luu();
  web.sendHeader("Location", String("/den?ok=1&k=") + lay_ma());
  web.send(303);
}

static void nhay_den() {
  if (!dung_ma()) { web.send(403, "text/plain", "Sai ma"); return; }
  den_giu();
  den_nhay(den_tim_id(web.arg("id").c_str()));
  web.send(204);
}

// ── Trang /may-in (3.2.0): IP máy tem cho tự in nhãn vận đơn + nút In thử ──
static void trang_may_in() {
  if (!dung_ma()) { form_ma(web.hasArg("k") ? "Sai mã." : ""); return; }
  char ip[16];
  may_in_ip(ip, sizeof ip);
  String h = F("<!doctype html><html lang=vi><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'><title>Máy in · deskbot</title>"
    "<style>body{margin:0;padding:24px;font:16px/1.5 -apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;"
    "color:#37352f;max-width:640px}h1{font-size:24px;margin:0 0 4px}p{color:#6f6e69;font-size:14px;margin:8px 0}"
    "input{font:inherit;padding:8px;border:1px solid rgba(55,53,47,.16);border-radius:6px;width:12em}"
    "button{font:600 15px/1 inherit;padding:10px 14px;border-radius:6px;border:0;background:#1f74c9;color:#fff;"
    "cursor:pointer;margin:8px 8px 0 0}button.p{background:#fff;color:#37352f;border:1px solid rgba(55,53,47,.16)}"
    ".ok{color:#3a7553}.loi{color:#c4554d}</style><h1>Máy in nhãn · deskbot</h1>"
    "<p>Lên vận đơn xong, deskbot tự gửi nhãn Đình sang máy tem qua Wi-Fi Studio (cổng 9100). "
    "Nhập IP máy tem (đã cố định trong router). Để trống = tắt tự in.</p>");
  if (web.hasArg("ok")) h += F("<p class=ok>Đã lưu.</p>");
  if (web.hasArg("sai")) h += F("<p class=loi>IP không đúng dạng (vd. 192.168.1.32).</p>");
  if (web.hasArg("thu")) h += F("<p>Đã gửi lệnh in thử, vài giây nữa máy sẽ in. Tải lại trang để xem kết quả.</p>");
  h += F("<form method=post action=/may-in/luu><input type=hidden name=k value=");
  h += lay_ma();
  h += F("><input name=ip inputmode=decimal placeholder='192.168.1.32' value=\"");
  h += thoat(ip);
  h += F("\"><br><button>Lưu</button><button class=p name=thu value=1>Lưu và in thử</button></form><p>Lần in gần nhất: ");
  String lc = may_in_lan_cuoi();
  h += lc.length() ? thoat(lc.c_str()) : String(F("chưa có"));
  h += F("</p></html>");
  web.send(200, "text/html; charset=utf-8", h);
}

static void luu_may_in() {
  if (!dung_ma()) { web.send(403, "text/plain", "Sai ma"); return; }
  bool ok = may_in_dat_ip(web.arg("ip"));
  bool thu = ok && web.hasArg("thu") && may_in_co();
  if (thu) may_in_xin_thu();
  web.sendHeader("Location", String("/may-in?") + (ok ? (thu ? "thu=1" : "ok=1") : "sai=1") + "&k=" + lay_ma());
  web.send(303);
}

void chup_man_bat() {
  if (dang_chay || WiFi.status() != WL_CONNECTED) return;
  MDNS.begin("deskbot");
  MDNS.addService("http", "tcp", 80);
  web.on("/", HTTP_GET, trang);
  web.on("/anh.bmp", HTTP_GET, gui_bmp);
  web.on("/den", HTTP_GET, trang_den);
  web.on("/den/luu", HTTP_POST, luu_den);
  web.on("/den/nhay", HTTP_GET, nhay_den);
  web.on("/may-in", HTTP_GET, trang_may_in);
  web.on("/may-in/luu", HTTP_POST, luu_may_in);
  web.begin();
  dang_chay = true;
}

void chup_man_tat() {
  if (!dang_chay) return;
  web.stop();
  MDNS.end();
  dang_chay = false;
}

void chup_man_chay() { if (dang_chay) web.handleClient(); }

String chup_man_link() { return String("http://deskbot.local/?k=") + lay_ma(); }
String chup_man_ma() { return lay_ma(); }
