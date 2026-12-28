// Màn hình báo tiền về ở Studio — Đình Collective (30/11/2026).
// Bo ES3C35P (ESP32-S3) hỏi server `/man-hinh/tien-ve` vài giây một lần, hiện
// tổng tiền vào hôm nay + các khoản mới nhất, kêu "ting ting" khi có tiền khách.
#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <lvgl.h>
#include <Preferences.h>
#include "cau_hinh.h"
#include "man_he_thong.h"
#include "man_cho.h"
#include "thoi_tiet.h"
#include "am_lich.h"
#include <time.h>
#include "esp_ota_ops.h"
#include "cai_dat.h"
#include "man_hinh_lcd.h"
#include "cam_ung.h"
#include "am_thanh.h"
#include "tien_ve.h"
#include "giao_dien.h"
#include "man_app.h"
#include "man_den.h"
#include "man_qr.h"
#include "chon_wifi.h"
#include "chup_man.h"
#include "may_in.h"
#include "cap_nhat.h"
#include "esp_system.h"
#include "esp_core_dump.h"
#include "esp_heap_caps.h"
#include "esp_task_wdt.h"

// Bắt tay TLS (kiểm chứng chỉ bằng bộ CA đầy đủ) + HTTPUpdate chạy trong loop(): 8 KB mặc định
// là sát nút. 1.8 có lần bấm "Cập nhật" xong bo tự khởi động lại; nghi tràn stack.
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

// Bo crash / bị watchdog thì ESP-IDF ghi core dump vào phân vùng "coredump" trên flash. Đọc
// tóm tắt (task gây lỗi + địa chỉ lệnh) để hiện lên bảng Thông tin và Serial — giải mã bằng
// firmware.elf của đúng Release đó: xtensa-esp32s3-elf-addr2line -pfiaC -e firmware.elf <địa chỉ>.
static String tom_tat_crash() {
  esp_core_dump_summary_t *s = (esp_core_dump_summary_t *)calloc(1, sizeof(esp_core_dump_summary_t));
  if (!s) return "";
  String r;
  if (esp_core_dump_get_summary(s) == ESP_OK) {
    char dong[200];
    int n = snprintf(dong, sizeof dong, "task %s pc %08lx bt", s->exc_task, (unsigned long)s->exc_pc);
    for (uint32_t i = 0; i < s->exc_bt_info.depth && i < 8 && n < (int)sizeof dong - 10; i++)
      n += snprintf(dong + n, sizeof dong - n, " %08lx", (unsigned long)s->exc_bt_info.bt[i]);
    r = dong;
  }
  free(s);
  return r;
}

// Lý do lần khởi động này — hiện ở dòng "Cập nhật" để biết bo vừa crash hay chỉ mất điện.
// Bo tự khởi động lại vì task tiền về đứng quá lâu (2.7.1): ghi vào RAM giữ qua ESP.restart().
static RTC_NOINIT_ATTR uint32_t tu_kd_ma;
static const uint32_t TU_KD_TIEN_VE = 0x7E5E7E01;

// Thời gian chạy của lần trước (3.1.1): loop() ghi mỗi 10 giây vào RAM RTC — còn nguyên qua
// crash / watchdog / ESP.restart(), mất khi mất điện (POWERON) nên kèm số kiểm.
static RTC_NOINIT_ATTR uint32_t rtc_kiem, rtc_phut_chay, rtc_ram_min;
static const uint32_t RTC_KIEM = 0xDE5C0B07;

// 3.1.0 trở về trước chỉ ghi lý do khi crash/watchdog/sụt nguồn; mất điện, nút reset, cổng USB
// reset hay ESP.restart() không rõ chỗ thì im lặng → bo "tự reset" mà màn Hệ thống không ghi gì.
// Giờ lý do nào cũng ghi.
static const char *ly_do_khoi_dong() {
  switch (esp_reset_reason()) {
    case ESP_RST_PANIC: return "vừa crash (panic)";
    case ESP_RST_INT_WDT: return "vừa treo (watchdog ngắt)";
    case ESP_RST_TASK_WDT: return "vừa treo (watchdog task)";
    case ESP_RST_WDT: return "vừa treo (watchdog)";
    case ESP_RST_SW: return tu_kd_ma == TU_KD_TIEN_VE ? "tự khởi động lại: mạng tiền về đứng > 2 phút"
                                                     : "được phần mềm khởi động lại";
    case ESP_RST_BROWNOUT: return "vừa sụt nguồn";
    case ESP_RST_POWERON: return "vừa mất điện / cắm lại nguồn";
    case ESP_RST_EXT: return "bị reset từ chân EN / nút reset";
    case ESP_RST_USB: return "bị cổng USB reset";
    case ESP_RST_DEEPSLEEP: return "vừa thức dậy từ ngủ sâu";
    case ESP_RST_SDIO: return "bị reset qua SDIO";
    default: return "khởi động lại không rõ lý do";
  }
}

static void ghi_rtc() {
  rtc_kiem = RTC_KIEM;
  rtc_phut_chay = millis() / 60000;
  rtc_ram_min = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024;
}

static lv_display_t *disp;
static uint8_t *buf1, *buf2, *buf_xoay;
static const uint32_t BUF_BYTES = UI_W * 40 * 2;

static bool dang_cai_dat = false;
static String phien_cu;
static uint32_t seq_cu = 0;
static uint32_t bat_dau_wifi = 0;

// ── Nối LVGL với màn ────────────────────────────────────────────────────────
static void ve_xong() { if (disp) lv_display_flush_ready(disp); }

static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *px) {
  lv_area_t vung = *a;
  lv_display_rotation_t rot = lv_display_get_rotation(d);
  if (rot != LV_DISPLAY_ROTATION_0) {
    lv_color_format_t cf = lv_display_get_color_format(d);
    int32_t w = lv_area_get_width(&vung), h = lv_area_get_height(&vung);
    uint32_t s_src = lv_draw_buf_width_to_stride(w, cf);
    uint32_t s_dst = lv_draw_buf_width_to_stride(
        (rot == LV_DISPLAY_ROTATION_180) ? w : h, cf);
    lv_draw_sw_rotate(px, buf_xoay, w, h, s_src, s_dst, rot, cf);
    lv_display_rotate_area(d, &vung);
    px = buf_xoay;
  }
  lv_draw_sw_rgb565_swap(px, lv_area_get_size(&vung));
  lcd_ve(vung.x1, vung.y1, vung.x2, vung.y2, px);
}

// Cửa sổ vẽ bắt đầu ở bội số của 4 và rộng bội số của 4 (các màn QSPI đời này
// hay đòi; bản đầu chỉ làm tròn 2 và màn lên sọc).
static void lam_tron(lv_event_t *e) {
  lv_area_t *a = (lv_area_t *)lv_event_get_param(e);
  a->x1 &= ~3; a->y1 &= ~3;
  a->x2 |= 3;  a->y2 |= 3;
}

// Chống dội (2.8.1): chip cảm ứng thỉnh thoảng trả MỘT lượt "không chạm" (hoặc lỗi I2C) giữa
// lúc ngón tay vẫn đang đè. LVGL hiểu thành nhả rồi chạm lại → một lần bấm thành hai ("0" ra
// "00" ở ô mã / bàn phím Wi-Fi). Giờ chỉ coi là nhả khi không thấy chạm liên tục NHA_MS;
// trong lúc đó giữ điểm cuối.
static const uint32_t NHA_MS = 70;
static void doc_cham(lv_indev_t *, lv_indev_data_t *data) {
  static int16_t x_giu = 0, y_giu = 0;
  static uint32_t luc_cham = 0;
  static bool dang_cham = false;
  int16_t x, y;
  if (cam_ung_doc(x, y)) {
    x_giu = x; y_giu = y;
    luc_cham = millis();
    dang_cham = true;
  } else if (dang_cham && millis() - luc_cham >= NHA_MS) {
    dang_cham = false;
  }
  data->point.x = x_giu;
  data->point.y = y_giu;
  data->state = dang_cham ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

// 90° hay 270° tuỳ chiều bo nằm trong vỏ; nút "Xoay màn 180°" đổi qua lại.
static lv_display_rotation_t xoay_hien_tai() {
  Preferences p; p.begin("manhinh", true);
  bool lat = p.getBool("lat", false); p.end();
  return lat ? LV_DISPLAY_ROTATION_270 : LV_DISPLAY_ROTATION_90;
}

static void khoi_dong_lvgl() {
  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return millis(); });
  disp = lv_display_create(LCD_W, LCD_H);
  // LVGL vẽ vào PSRAM; chỉ buf_xoay (cái thật sự gửi qua DMA, vì màn luôn xoay 90/270) cần RAM
  // trong. Trước 1.8 cả ba nằm RAM trong (~115 KB) nên TLS tới GitHub hết RAM (lỗi -141).
  buf1 = (uint8_t *)heap_caps_malloc(BUF_BYTES, MALLOC_CAP_SPIRAM);
  buf2 = (uint8_t *)heap_caps_malloc(BUF_BYTES, MALLOC_CAP_SPIRAM);
  buf_xoay = (uint8_t *)heap_caps_malloc(BUF_BYTES, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  lv_display_set_buffers(disp, buf1, buf2, BUF_BYTES, LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(disp, flush);
  lv_display_add_event_cb(disp, lam_tron, LV_EVENT_INVALIDATE_AREA, nullptr);
  lv_display_set_rotation(disp, xoay_hien_tai());
  lv_indev_t *in = lv_indev_create();
  lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(in, doc_cham);
}

// ── Wi-Fi ────────────────────────────────────────────────────────────────────
static void mo_cai_dat(const char *ly_do) {
  String ten, mk;
  chup_man_tat();
  WiFi.disconnect(true);
  cong_cai_dat_mo(ten, mk);
  gd_cai_dat(ten, mk, ly_do);
  dang_cai_dat = true;
}

static int wifi_thu = 0;                    // đang thử cai_dat.ds_ten[wifi_thu] (2.2.0)
static const uint32_t THU_MOI_MANG_MS = 25000;
static void gui_ds_wifi() { gd_dat_ds_wifi(cai_dat.ds_ten, cai_dat.n_wifi); }

// ── Màn vào Wi-Fi kiểu terminal (1.9.7) ────────────────────────────────────────
// Hiện từ lúc vào Wi-Fi tới khi lấy được dữ liệu lần đầu; spinner | / - \ bằng chữ mono.
static bool man_wifi = false;
static int d_join = -1, d_get = -1;
static bool da_vao = false;
static uint32_t vao_luc = 0;

static void man_wifi_mo() {
  term_mo("NETWORK", "WI-FI");
  term_dong("device   %s", "deskbot");
  term_dong("mac      %s", WiFi.macAddress().c_str());
  term_dong("ssid     %s", cai_dat.wifi_ten.c_str());
  term_ke();
  d_join = -1;
  d_get = -1;
  da_vao = false;
  term_chan("tap screen to pick another wi-fi.");
  man_wifi = true;
}

static void man_wifi_chay() {
  if (!man_wifi) return;
  if (!term_dang_mo()) { man_wifi = false; return; }
  static uint32_t lan = 0;
  if (millis() - lan < 120) return;
  lan = millis();
  static const char quay[] = "|/-\\";
  char c = quay[(millis() / 120) % 4];
  uint32_t ms = millis() - bat_dau_wifi;
  if (!da_vao) {
    if (WiFi.status() == WL_CONNECTED) {
      da_vao = true;
      vao_luc = millis();
      term_sua(d_join, "[ ok ] join     %lu.%lus", ms / 1000, ms / 100 % 10);
      term_dong("[ ok ] dhcp     %s", WiFi.localIP().toString().c_str());
      term_dong("[ ok ] rssi     %d dBm", WiFi.RSSI());
      d_get = term_dong("[ %c  ] GET /man-hinh/tien-ve", c);
      term_chan("waiting for sidebot. tap screen to pick another wi-fi.");
    } else {
      char thanh[21];
      uint32_t han = cai_dat.n_wifi > 1 ? THU_MOI_MANG_MS : 60000;
      int day = ms >= han ? 20 : (int)(ms * 20 / han);
      for (int k = 0; k < 20; k++) thanh[k] = k < day ? '#' : '.';
      thanh[20] = 0;
      term_sua(d_join, "[ %c  ] join     %2lus [%s]", c, ms / 1000, thanh);
    }
  } else if (d_get >= 0) {
    term_sua(d_get, "[ %c  ] GET /man-hinh/tien-ve  %lus", c, (millis() - vao_luc) / 1000);
  }
}

// Lấy được dữ liệu lần đầu: in dòng ok, giữ 0,6 s cho kịp nhìn rồi nhường màn chính.
static void man_wifi_xong() {
  if (!man_wifi) return;
  if (d_get >= 0) term_sua(d_get, "[ ok ] GET /man-hinh/tien-ve");
  term_dong("[ >> ] start");
  delay(600);
  man_wifi = false;
}

// Lỗi khi chưa lấy được lần nào: in một dòng [fail] + gợi ý (tiếng Anh), vẫn thử lại.
static void man_wifi_loi(int ma) {
  term_dong("[fail] server %d  ram %uk", ma, (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
  term_dong("       %s", ma == 401 ? "token rejected. tap screen to re-enter."
                        : ma == 503 ? "display endpoint closed on server."
                        : "server waking up. retrying...");
  if (d_get >= 0) d_get = term_dong("[ |  ] GET /man-hinh/tien-ve");
}

// Wi-Fi đã lưu (2.2.0): thử mạng chính trước; 25 giây không vào được thì thử lần lượt các
// mạng đã lưu khác (đổi chỗ ngồi / mạng Studio tắt). Hết danh sách mới mở cài đặt.

static void bat_dau_mang(int i) {
  wifi_thu = i;
  const String &ten = cai_dat.n_wifi ? cai_dat.ds_ten[i] : cai_dat.wifi_ten;
  const String &mk = cai_dat.n_wifi ? cai_dat.ds_mk[i] : cai_dat.wifi_mk;
  WiFi.begin(ten.c_str(), mk.c_str());
  bat_dau_wifi = millis();
}

// ── Chọn Wi-Fi trên màn (2.8.0) ───────────────────────────────────────────────
// Kết quả dò → danh sách cho màn chọn: bỏ mạng ẩn, gộp trùng tên (giữ sóng mạnh nhất), mạng
// đã lưu lên đầu rồi xếp theo sóng.
static MangWifi ds_quet[16];
static int doc_quet(int n) {
  int k = 0;
  for (int i = 0; i < n; i++) {
    String t = WiFi.SSID(i);
    if (t.isEmpty()) continue;
    int j = 0;
    while (j < k && t != ds_quet[j].ten) j++;
    if (j < k) { if (WiFi.RSSI(i) > ds_quet[j].rssi) ds_quet[j].rssi = WiFi.RSSI(i); continue; }
    if (k >= 16) continue;
    MangWifi &m = ds_quet[k++];
    snprintf(m.ten, sizeof m.ten, "%s", t.c_str());
    m.rssi = WiFi.RSSI(i);
    m.mo = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    m.da_luu = false;
    for (int s = 0; s < cai_dat.n_wifi; s++) if (cai_dat.ds_ten[s] == t) m.da_luu = true;
  }
  for (int a = 1; a < k; a++)                                   // xếp chèn: đã lưu trước, sóng mạnh trước
    for (int b = a; b > 0; b--) {
      const MangWifi &x = ds_quet[b - 1], &y = ds_quet[b];
      bool doi = (y.da_luu && !x.da_luu) || (y.da_luu == x.da_luu && y.rssi > x.rssi);
      if (!doi) break;
      MangWifi t = ds_quet[b]; ds_quet[b] = ds_quet[b - 1]; ds_quet[b - 1] = t;
    }
  WiFi.scanDelete();
  return k;
}

static bool cw_quet = false;           // đang dò bất đồng bộ cho màn chọn
static bool cw_tu_cd = false;          // mở từ Cài đặt (huỷ thì về Cài đặt, không khởi động lại)
static void cw_bat_dau_quet() {
  WiFi.scanDelete();
  WiFi.scanNetworks(true);
  cw_quet = true;
}
static void mo_chon_wifi(const char *ly_do, bool tu_cd) {
  man_wifi = false;
  cw_tu_cd = tu_cd;
  if (!tu_cd || WiFi.status() != WL_CONNECTED) WiFi.disconnect(false);   // đang vào mạng khác thì dò chậm/lỗi
  cw_mo(ly_do);
  cw_bat_dau_quet();
}

// Chuyển sang mạng khác: màn terminal ghi lại rồi khởi động lại (đường vào Wi-Fi lúc mở máy đã
// chắc chạy, khỏi phải nối lại giữa chừng với kết nối TLS đang giữ).
static void chuyen_va_khoi_dong(const char *ten) {
  term_mo("WI-FI", "SWITCH");
  term_dong("[ ok ] saved    %s", ten);
  term_dong("[ >> ] restart  join on boot");
  delay(900);
  ESP.restart();
}

static void chon_wifi_chay() {
  if (!cw_dang_mo()) return;
  if (cw_quet) {
    int n = WiFi.scanComplete();
    if (n != WIFI_SCAN_RUNNING) { cw_quet = false; cw_dat_ds(ds_quet, n < 0 ? -1 : doc_quet(n)); }
  }
  char ten[33], mk[65];
  bool da_luu = false;
  switch (cw_ket_qua(ten, sizeof ten, mk, sizeof mk, &da_luu)) {
    case CW_CHON:
      cw_dong();
      if (da_luu) { for (int i = 0; i < cai_dat.n_wifi; i++) if (cai_dat.ds_ten[i] == ten) cai_dat_wifi_chon(i); }
      else cai_dat_wifi_them(ten, mk);
      chuyen_va_khoi_dong(ten);
      break;
    case CW_DO_LAI: if (!cw_quet) cw_bat_dau_quet(); break;
    case CW_QR: cw_dong(); mo_cai_dat("Đổi Wi-Fi hoặc token."); break;
    case CW_HUY:
      cw_dong();
      if (cw_tu_cd) gd_mo_cd();
      else ESP.restart();                // lúc mở máy: thử lại các mạng đã lưu từ đầu
      break;
    default: break;
  }
}

// Lúc mở máy: dò trước (~2 giây) rồi vào mạng đã lưu có sóng mạnh nhất — mang bo từ văn phòng về
// nhà là tự vào Wi-Fi nhà, không phải chờ thử mạng văn phòng hỏng. Không thấy mạng nào đã lưu
// thì mở luôn màn chọn Wi-Fi.
static void vao_wifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("deskbot");
  WiFi.setAutoReconnect(true);
  man_wifi_mo();
  int dq = term_dong("[ .. ] scan");
  int n = WiFi.scanNetworks();
  int k = n > 0 ? doc_quet(n) : 0;
  if (k && ds_quet[0].da_luu) {
    for (int i = 0; i < cai_dat.n_wifi; i++)
      if (cai_dat.ds_ten[i] == ds_quet[0].ten && i) { cai_dat_wifi_chon(i); gui_ds_wifi(); }
    term_sua(dq, "[ ok ] scan     %d found, best saved %d dBm", k, ds_quet[0].rssi);
    term_sua(2, "ssid     %s", cai_dat.wifi_ten.c_str());
    d_join = term_dong("[ |  ] join");
    bat_dau_mang(0);
  } else if (k) {
    term_sua(dq, "[fail] scan     %d found, none saved", k);
    mo_chon_wifi("no saved wi-fi nearby. tap one to join:", false);
    cw_dat_ds(ds_quet, k);
    cw_quet = false;
  } else {
    term_sua(dq, "[fail] scan     nothing found, trying saved list");
    d_join = term_dong("[ |  ] join");
    bat_dau_mang(0);
  }
}

// Gọi trong loop khi chưa từng vào được: hết giờ mạng này thì chuyển mạng đã lưu kế tiếp.
// true = đã thử hết, nên mở cài đặt.
static bool thu_mang_khac() {
  uint32_t han = cai_dat.n_wifi > 1 ? THU_MOI_MANG_MS : 60000;
  if (millis() - bat_dau_wifi <= han) return false;
  if (wifi_thu + 1 >= cai_dat.n_wifi) return true;
  WiFi.disconnect();
  bat_dau_mang(wifi_thu + 1);
  if (man_wifi) {
    term_dong("[fail] %s", cai_dat.ds_ten[wifi_thu - 1].c_str());
    d_join = term_dong("[ |  ] join  %s", cai_dat.ds_ten[wifi_thu].c_str());
  }
  return false;
}

static String trang_thai_cn;          // dòng "Cập nhật: …" trên bảng Thông tin
static String ghi_chu_kd;             // "lần trước bo vừa crash…" — giữ tới lần khởi động sau
static TrangThai tt_cuoi;              // để vẽ lại màn chính nếu cập nhật hỏng
static bool co_tt = false;
static bool cn_loi = false;            // lần hỏi bản mới gần nhất lỗi → thử lại sau 10 phút
static void cap_nhat_thong_tin();

// Hỏi bản mới; có thì cài luôn (bo tự khởi động lại, đồng bộ lại không kêu).
static void kiem_tra_cap_nhat() {
  int so = 0;
  Serial.printf("[cap-nhat] hỏi; RAM trong %u, stack loop còn %u\n",
                heap_caps_get_free_size(MALLOC_CAP_INTERNAL), uxTaskGetStackHighWaterMark(nullptr));
  KetQuaCapNhat r = cap_nhat_kiem_tra(so);
  cn_loi = (r == CN_LOI);
  if (r == CN_MOI_NHAT) trang_thai_cn = "bản mới nhất";
  else if (r == CN_LOI) {
    trang_thai_cn = String(cap_nhat_loi());
    // Đang đứng ở màn Wi-Fi (chưa lấy được dữ liệu): in ra để nhìn màn là biết, không im lặng.
    if (man_wifi) term_dong("[fail] ota check  retry in 10 min");
  }
  else {
    char pb[16];
    if (so >= 100) snprintf(pb, sizeof pb, "%d.%d.%d", so / 100, so / 10 % 10, so % 10);
    else snprintf(pb, sizeof pb, "%d.%d", so / 10, so % 10);
    // Màn terminal: in từng bước đang chạy (tiếng Anh, đen/trắng).
    const esp_partition_t *dang = esp_ota_get_running_partition();
    const esp_partition_t *toi = esp_ota_get_next_update_partition(nullptr);
    man_wifi = false;                  // màn terminal chuyển sang việc cập nhật
    char phai[32]; snprintf(phai, sizeof phai, "v%s > v%s", PHIEN_BAN, pb);
    term_mo("FIRMWARE UPDATE", phai);
    term_dong("device   %s  esp32-s3 16M/8M", WiFi.getHostname());
    term_dong("running  v%s  %s", PHIEN_BAN, GIO_RA_BAN[0] ? GIO_RA_BAN : "local build");
    term_dong("target   v%s", pb);
    term_dong("repo     nhaajtasnh/dinh-collective-deskbot");
    term_dong("slot     %s -> %s", dang ? dang->label : "?", toi ? toi->label : "?");
    term_ke();
    term_dong("[ ok ] GET phien-ban.txt -> %d", so);
    chup_man_tat();
    term_dong("[ ok ] stop  screenshot server");
    term_chan("unplugging is safe: v" PHIEN_BAN " stays on flash");
    cap_nhat_cai();                    // thành công thì không quay lại đây
    delay(5000);                       // để kịp đọc dòng [fail] rồi mới về màn chính
    trang_thai_cn = String(cap_nhat_loi());
    cn_loi = true;
    chup_man_bat();
    if (co_tt) gd_cap_nhat(tt_cuoi, -1);
  }
  cap_nhat_thong_tin();
}

static void cap_nhat_thong_tin() {
  ThongTin t;
  t.ip = WiFi.localIP().toString();
  t.wifi = WiFi.SSID();
  t.rssi = WiFi.RSSI();
  t.server = cai_dat.server;
  t.codec = am_thanh_codec();
  t.cam_ung = cam_ung_chan();
  t.chup = chup_man_link();
  t.chup_ngan = "deskbot.local";
  t.chup_ma = chup_man_ma();
  t.cap_nhat = ghi_chu_kd.isEmpty() ? trang_thai_cn : trang_thai_cn + " · " + ghi_chu_kd;
  gd_dat_thong_tin(t);
}

// Đêm (22:00–07:00 theo giờ server) giảm sáng.
// 22:00–7:00 tối còn 1/4 độ sáng đã chọn (thấp nhất 5%) — kéo thanh độ sáng ban đêm vẫn có tác dụng.
static bool dang_dem = false;
static int sang_thuc(int chon) { return dang_dem ? max(5, chon / 4) : chon; }
static void chinh_do_sang(const String &hhmm) {
  int h = hhmm.substring(0, 2).toInt();
  dang_dem = hhmm.length() >= 2 && (h >= 22 || h < 7);
  lcd_do_sang(sang_thuc(cai_dat.do_sang));
}
static void doi_am_luong(int pt, bool luu) {
  cai_dat.am_luong = pt;
  cai_dat.im_lang = pt == 0;
  if (pt) am_thanh_dat_am_luong(pt);
  if (luu) { cai_dat_luu(); if (pt) am_thanh_ting(1); }   // thả tay: lưu + kêu thử
}

static void doi_do_sang(int phan_tram, bool luu) {
  cai_dat.do_sang = phan_tram;
  lcd_do_sang(sang_thuc(phan_tram));
  if (luu) cai_dat_luu();
}

// ── Màn chờ đồng hồ lật (2.0) ──────────────────────────────────────────────────
static const uint32_t CHO_SAU_MS = 2UL * 60 * 1000;   // không chạm 2 phút → màn chờ

static bool co_gio() { return time(nullptr) > 1700000000; }

static String so_tien(int64_t v) {          // 350000 → "+350.000đ"
  char s[24]; snprintf(s, sizeof s, "%lld", (long long)(v < 0 ? -v : v));
  String r; int n = strlen(s);
  for (int i = 0; i < n; i++) { r += s[i]; if ((n - i - 1) % 3 == 0 && i < n - 1) r += '.'; }
  return String(v < 0 ? "−" : "+") + r + "đ";
}

static void mc_chip(const TrangThai &tt) {
  int k = -1;
  for (int i = 0; i < tt.n; i++)
    if (!tt.gd[i].noi_bo && (k < 0 || tt.gd[i].seq > tt.gd[k].seq)) k = i;
  if (k < 0) { mc_tien("", ""); return; }
  const GiaoDich &g = tt.gd[k];
  // Giờ trước (luôn thấy), rồi người gửi / nội dung CK — đơn hàng thì nội dung có mã DH.
  // Tiền ra (2.3.0): cùng chip, số "−…", chấm đỏ gạch; người = bên nhận.
  String ai = g.nguoi_gui.length() ? g.nguoi_gui : g.noi_dung;
  String ct = g.gio.length() ? g.gio : String("");
  if (ai.length()) ct += (ct.length() ? " · " : "") + ai;
  mc_tien(so_tien(g.so_tien).c_str(), ct.c_str(), g.so_tien < 0);
}

static void mc_ve_gio(bool ep) {
  static int phut_cu = -1;
  struct tm t;
  time_t now = time(nullptr);
  localtime_r(&now, &t);
  if (!ep && t.tm_min == phut_cu) return;
  phut_cu = t.tm_min;
  static const char *THU[] = {"Chủ Nhật", "Thứ Hai", "Thứ Ba", "Thứ Tư", "Thứ Năm", "Thứ Sáu", "Thứ Bảy"};
  char duong[48], am[64];
  snprintf(duong, sizeof duong, "%s, %d tháng %d năm %d", THU[t.tm_wday], t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
  AmLich a = am_lich(t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
  snprintf(am, sizeof am, "Âm lịch %d tháng %d%s · %s", a.ngay, a.thang, a.nhuan ? " nhuận" : "", can_chi_nam(a.nam));
  mc_gio(t.tm_hour, t.tm_min, duong, am);
}

static void mc_chay() {
  MCThoiTiet t;
  if (thoi_tiet_lay(t)) mc_thoi_tiet(t);
  else if (int l = thoi_tiet_loi()) {
    static int l_cu = 0;
    if (l != l_cu) {
      l_cu = l;
      char s[32];
      snprintf(s, sizeof s, l == -9 ? "chờ Wi-Fi..." : "lỗi %d, thử lại...", l);
      mc_thoi_tiet_loi(s);
    }
  }
  if (mc_dang_mo()) {
    mc_ve_gio(false);
    if (mc_da_cham()) gd_ve_man_chinh();
  } else if (co_tt && co_gio() && gd_o_man_chinh() && lv_display_get_inactive_time(nullptr) > CHO_SAU_MS) {
    mc_ve_gio(true);
    mc_mo();
  }
}

// ── Chạy ────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  Serial.printf("[khoi-dong] Phiên bản %s\n", PHIEN_BAN);
  {
    esp_reset_reason_t ma = esp_reset_reason();
    const char *ld = ly_do_khoi_dong();
    bool co_rtc = rtc_kiem == RTC_KIEM && ma != ESP_RST_POWERON && ma != ESP_RST_BROWNOUT;
    ghi_chu_kd = String("lần trước bo ") + ld;
    if (co_rtc) {
      char s[48];
      snprintf(s, sizeof s, " sau %luh%02lu chạy, RAM thấp nhất %lu KB",
               (unsigned long)(rtc_phut_chay / 60), (unsigned long)(rtc_phut_chay % 60), (unsigned long)rtc_ram_min);
      ghi_chu_kd += s;
    }
    bool loi = ma == ESP_RST_PANIC || ma == ESP_RST_INT_WDT || ma == ESP_RST_TASK_WDT || ma == ESP_RST_WDT;
    String cd = loi ? tom_tat_crash() : String();
    Serial.println("[khoi-dong] " + ghi_chu_kd + (cd.length() ? " · " + cd : ""));
    // Ghi cả backtrace (2.7.1): chỉ task + pc thì không biết hàm nào gọi tới (2.6.0 treo ở
    // pc 400559dd = ROM _xtos_set_intlevel, cần bt mới lần ra).
    if (cd.length()) ghi_chu_kd += " · " + cd;
    // Gửi kèm lượt hỏi tiền về để đọc trên log Render (3.1.1). Chỉ chữ/số/gạch: không cần mã hoá.
    char kd[160];
    int n = snprintf(kd, sizeof kd, "&kd=%d&truoc=%ld", (int)ma, co_rtc ? (long)rtc_phut_chay : -1L);
    if (cd.length()) {
      String c = cd; c.replace(" ", "-");
      snprintf(kd + n, sizeof kd - n, "&cd=%s", c.c_str());
    }
    tien_ve_dat_chan_doan(kd);
    // Core dump cũ nằm lại trên flash qua các lần mất điện; đã đọc thì xoá để lần sau không lẫn.
    if (loi) esp_core_dump_image_erase();
    rtc_kiem = 0;
  }
  tu_kd_ma = 0;

  // Arduino-ESP32 3.x/4.x (ESP-IDF 5/6) cho watchdog canh IDLE của CẢ HAI lõi, không chỉ CPU0
  // như các ghi chú cũ tưởng. Task mạng ở CPU1 (tien_ve, thời tiết, đèn) đọc HTTPS qua
  // Stream::timedRead() — vòng lặp bận KHÔNG nhường CPU tới hết timeout (8–15 s) khi một gói
  // đến dở (Wi-Fi yếu) → IDLE1 đói > 5 s → watchdog khởi động lại bo (2.6.0, 02/12: task
  // tien_ve). Bỏ IDLE1 khỏi watchdog; đứng thật thì loop() tự khởi động lại (xem tien_ve_nhip).
  bool bo_idle1 = disableCore1WDT();
  Serial.printf("[khoi-dong] watchdog IDLE1: %s\n", bo_idle1 ? "đã bỏ" : "không canh sẵn");
  cai_dat_doc();
  may_in_bat_dau();               // tự in nhãn vận đơn (3.2.0): IP máy tem từ NVS
  Wire.begin(I2C_SDA, I2C_SCL, 100000);   // 100 kHz như driver cảm ứng Sitronix

  // In các chip I2C thấy được — để chẩn đoán qua Serial Monitor.
  Serial.print("[i2c]");
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) Serial.printf(" 0x%02X", a);
  }
  Serial.println();

  if (!lcd_bat_dau(ve_xong)) Serial.println("[lcd] khởi động QSPI thất bại");
  lcd_do_sang(cai_dat.do_sang);
  // lcd_man_thu(2500);  // 4 dải màu thử đường truyền — đã qua trên bo thật (v1.1)
  khoi_dong_lvgl();
  he_thong_khoi_dong(PHIEN_BAN, GIO_RA_BAN);   // splash: logo 庭 · deskbot by Dinh Collective
  uint32_t splash = millis();
  cam_ung_bat_dau();
  am_thanh_bat_dau();
  gd_tao();
  gd_dat_ham_do_sang(doi_do_sang, cai_dat.do_sang);
  gd_dat_im_lang(cai_dat.im_lang);
  gd_dat_ham_am_luong(doi_am_luong, cai_dat.am_luong);
  gui_ds_wifi();
  if (cai_dat.am_luong) am_thanh_dat_am_luong(cai_dat.am_luong);
  mc_tao();
  ma_tao();
  mq_tao();
  lcd_do_sang(cai_dat.do_sang);
  Serial.printf("[man-hinh] cảm ứng=%s âm thanh=%s\n", cam_ung_chip(), am_thanh_codec());
  while (millis() - splash < 2200) delay(10);   // splash đứng ít nhất ~2 s

  if (!cai_dat_du()) mo_cai_dat("Chưa có Wi-Fi hoặc token.");
  else vao_wifi();
  tien_ve_bat_dau();
  thoi_tiet_bat_dau();
  if (!cai_dat.im_lang) am_thanh_ting(1);   // kêu thử một tiếng lúc bật
}

void loop() {
  lv_timer_handler();
  gd_tick();

  if (dang_cai_dat) {
    cong_cai_dat_chay();
    if (gd_su_kien() == SK_HUY_CAI) { delay(200); ESP.restart(); }   // "Huỷ, giữ Wi-Fi cũ"
    if (cong_cai_dat_xong()) { delay(1500); ESP.restart(); }
    delay(5);
    return;
  }

  // Không vào được Wi-Fi sau 60 s → mở chế độ cài đặt (vẫn giữ Wi-Fi cũ đã lưu).
  chon_wifi_chay();
  if (!cw_dang_mo() && WiFi.status() != WL_CONNECTED && bat_dau_wifi && phien_cu.isEmpty() && thu_mang_khac()) {
    bat_dau_wifi = 0;
    mo_chon_wifi("saved wi-fi not reachable. tap one to join:", false);
    return;
  }
  // Vào được bằng mạng dự phòng: lần sau thử nó trước.
  if (wifi_thu && WiFi.status() == WL_CONNECTED) { cai_dat_wifi_chon(wifi_thu); wifi_thu = 0; gui_ds_wifi(); }
  if (WiFi.status() == WL_CONNECTED) {
    chup_man_bat();
    static bool da_ntp = false;            // giờ cho màn chờ: NTP, múi giờ VN
    if (!da_ntp) { da_ntp = true; configTzTime("ICT-7", "pool.ntp.org", "time.google.com"); }
  }
  chup_man_chay();
  // Hỏi bản mới: lần đầu sau khi đã lấy được dữ liệu (hoặc 2 phút sau khi vào Wi-Fi mà
  // vẫn chưa lấy được — để bản sửa lỗi vẫn tới được màn đang hỏng), rồi mỗi 6 giờ.
  // Lần hỏi lỗi thì thử lại sau 10 phút (2.1.0 hỏi lỗi một lần rồi chờ 6 giờ → phải nạp USB).
  static uint32_t lan_hoi_cn = 0;
  static bool da_hoi_cn = false;
  bool san_sang = co_tt || (bat_dau_wifi && millis() - bat_dau_wifi > 120000);
  if (san_sang && WiFi.status() == WL_CONNECTED &&
      (!da_hoi_cn || millis() - lan_hoi_cn > (cn_loi ? 10UL * 60 * 1000 : 6UL * 3600 * 1000))) {
    da_hoi_cn = true;
    lan_hoi_cn = millis();
    kiem_tra_cap_nhat();
  }

  // Tự in nhãn vận đơn (3.2.0): task tiền về in xong / hỏng thì báo một dòng dưới màn chính.
  {
    char chu[64];
    bool ok = false;
    if (may_in_lay_bao(chu, sizeof chu, &ok)) gd_toast(chu, ok ? 5000 : 10000);
  }

  TrangThai tt;
  if (tien_ve_lay(tt)) {
    man_wifi_xong();
    int moi = -1, so_moi = 0, so_ra = 0;
    if (tt.phien != phien_cu) {
      // Lần đầu, hoặc server vừa khởi động lại: đồng bộ, không kêu.
      phien_cu = tt.phien;
    } else {
      for (int i = tt.n - 1; i >= 0; i--) {
        if (tt.gd[i].seq > seq_cu && !tt.gd[i].noi_bo) { (tt.gd[i].so_tien < 0 ? so_ra : so_moi)++; moi = i; }
      }
    }
    seq_cu = tt.moi_nhat;
    tt_cuoi = tt; co_tt = true;
    mc_chip(tt);
    gd_cap_nhat(tt, moi);
    gd_trang_thai_mang(true, "");
    chinh_do_sang(tt.bay_gio);
    static uint32_t lan_ting = 0;
    if (so_moi && !cai_dat.im_lang) { am_thanh_ting(min(so_moi, 3)); lan_ting = millis(); }
    if (so_ra && !cai_dat.im_lang) am_thanh_ra(min(so_ra, 2));     // xếp hàng sau tiếng ting
    // Màn QR tại quầy (3.0.0). Đơn vừa "đã nhận": kêu ting nếu tiền chưa kêu vừa xong — đơn
    // MB thì Casso đã kêu cùng lượt; quỹ Như / tiền mặt (người bán bấm xác nhận) thì chưa.
    gd_dat_quay(tt);
    if (mq_cap_nhat(tt.qr) && !cai_dat.im_lang && millis() - lan_ting > 10000) am_thanh_ting(1);
    cap_nhat_thong_tin();
  } else {
    int lien_tiep = 0;
    int loi = tien_ve_loi(&lien_tiep);
    if (lien_tiep >= 3) {
      const char *chu = loi == 401 ? "SAI TOKEN — đổi trong cài đặt"
                      : loi == 503 ? "SERVER CHƯA BẬT CỬA MÀN HÌNH"
                      : WiFi.status() != WL_CONNECTED ? "MẤT WI-FI" : "MẤT KẾT NỐI SERVER";
      if (!phien_cu.isEmpty()) gd_trang_thai_mang(false, chu);
      else if (WiFi.status() == WL_CONNECTED) {
        // Chưa lấy được lần nào: báo ngay trên màn chờ, kèm cách sửa.
        static int loi_da_bao = 1;
        if (loi != loi_da_bao) {
          loi_da_bao = loi;
          String s = String("Đã vào Wi-Fi nhưng chưa lấy được dữ liệu:\n") + chu + " (mã " + String(loi) + ")" +
                     (loi == 401 ? "\n\nChạm vào màn để mở cài đặt và nhập lại token." :
                      loi == 503 ? "\n\nServer chưa bật cửa cho màn hình." :
                      "\n\nServer có thể đang khởi động, màn sẽ tự thử lại.");
          if (man_wifi) man_wifi_loi(loi);
          else gd_bao_loi_cho(s.c_str());
        }
      }
    }
  }

  // Thay watchdog IDLE1: task tiền về không đi hết một vòng trong 2 phút (mọi timeout của nó
  // ≤ 15 s mỗi lượt) là đứng thật → khởi động lại, lần sau bảng Hệ thống ghi lý do.
  static uint32_t lan_rtc = 0;
  if (millis() - lan_rtc > 10000) { lan_rtc = millis(); ghi_rtc(); }

  uint32_t nhip = tien_ve_nhip();
  if (nhip && millis() - nhip > 120000UL) {
    Serial.println("[treo] task tien_ve đứng > 2 phút, khởi động lại");
    tu_kd_ma = TU_KD_TIEN_VE;
    delay(100);
    ESP.restart();
  }

  man_wifi_chay();
  mc_chay();
  ma_chay();
  md_chay();
  mq_chay();
  static uint32_t lan_wifi = 0;
  if (millis() - lan_wifi > 2000) {
    lan_wifi = millis();
    gd_dat_wifi(WiFi.RSSI(), WiFi.status() == WL_CONNECTED);
  }
  if (man_wifi && term_da_cham()) { mo_chon_wifi("tap a network. * = saved", false); return; }

  switch (gd_su_kien()) {
    case SK_DOI_TIENG:
      cai_dat.im_lang = !cai_dat.im_lang;
      cai_dat_luu();
      gd_dat_im_lang(cai_dat.im_lang);
      if (!cai_dat.im_lang) am_thanh_ting(1);
      break;
    case SK_XOAY: {
      Preferences p; p.begin("manhinh", false);
      p.putBool("lat", !p.getBool("lat", false)); p.end();
      lv_display_set_rotation(disp, xoay_hien_tai());
      break;
    }
    case SK_CAP_NHAT:
      trang_thai_cn = "đang hỏi bản mới…";
      cap_nhat_thong_tin();
      lv_refr_now(nullptr);
      kiem_tra_cap_nhat();
      break;
    case SK_MAN_CHO:
      if (co_gio()) { mc_ve_gio(true); mc_mo(); }
      break;
    case SK_CAI_LAI_WIFI:                 // Cài đặt › Wi-Fi › "Thêm Wi-Fi khác…"
      mo_chon_wifi("tap a network. * = saved", true);
      break;
    case SK_CHON_WIFI:                    // Cài đặt › Wi-Fi › chạm mạng đã lưu: chọn rồi khởi động lại
      cai_dat_wifi_chon(gd_wifi_so());
      chuyen_va_khoi_dong(cai_dat.wifi_ten.c_str());
      break;
    case SK_CHON_QUAY: {                  // Cài đặt › Quầy: lượt hỏi kế tiếp (≤ 4 s) đã theo quầy mới
      int i = gd_quay_so();
      if (co_tt && i >= 0 && i < tt_cuoi.n_quay) {
        cai_dat.quay = tt_cuoi.quay_ds[i].id;
        cai_dat_luu();
        mq_cap_nhat(QrDon{});              // đơn của quầy cũ (nếu đang hiện) thôi hiện
      }
      break;
    }
    case SK_XOA_WIFI:
      cai_dat_wifi_xoa(gd_wifi_so());
      gui_ds_wifi();
      break;
    default: break;
  }
  delay(5);
}
