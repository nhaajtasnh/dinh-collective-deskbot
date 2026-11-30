#include "chup_man.h"
#include "cau_hinh.h"
#include "cai_dat.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <lvgl.h>
#include "esp_heap_caps.h"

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
    "t.href=c.toDataURL('image/png');t.download='man-hinh-'+d.getFullYear()+p(d.getMonth()+1)+p(d.getDate())+'-'+p(d.getHours())+p(d.getMinutes())+p(d.getSeconds())+'.png'};"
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

void chup_man_bat() {
  if (dang_chay || WiFi.status() != WL_CONNECTED) return;
  MDNS.begin("dinh-man-hinh");
  MDNS.addService("http", "tcp", 80);
  web.on("/", HTTP_GET, trang);
  web.on("/anh.bmp", HTTP_GET, gui_bmp);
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

String chup_man_link() { return String("http://dinh-man-hinh.local/?k=") + lay_ma(); }
String chup_man_ma() { return lay_ma(); }
