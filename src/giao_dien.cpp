// Giao diện màn ngang 480×320, ngôn ngữ Notion (bản sáng), cùng bảng màu với các trang
// nội bộ trên web (30/11/2026). Màu rgba của web đã trộn sẵn lên nền trắng. Chữ: Inter.
#include "giao_dien.h"
#include "cau_hinh.h"
#include "man_cho.h"
#include <lvgl.h>

LV_FONT_DECLARE(font_vn_14);
LV_FONT_DECLARE(font_vn_16);
LV_FONT_DECLARE(font_vn_16b);
LV_FONT_DECLARE(font_vn_20);
LV_FONT_DECLARE(font_vn_28);
LV_FONT_DECLARE(font_so_56);

#define C_NEN       lv_color_hex(0xFFFFFF)   // --ground
#define C_CHU       lv_color_hex(0x37352F)   // --ink
#define C_MO        lv_color_hex(0x6F6E69)   // --muted
#define C_NHAT      lv_color_hex(0x9B9A97)   // --faint trên nền trắng
#define C_KE        lv_color_hex(0xEDEDEC)   // --line
#define C_KE_DAM    lv_color_hex(0xDFDFDE)   // --line-strong
#define C_CALLOUT   lv_color_hex(0xF1F1EF)   // --callout
#define C_TAG       lv_color_hex(0xE3E2E0)   // --tag
#define C_XANH      lv_color_hex(0x1F74C9)   // --accent
#define C_OK        lv_color_hex(0x3A7553)   // --ok
#define C_OK_NEN    lv_color_hex(0xDBEDDB)   // nháy khoản mới (đậm hơn --ok-wash để nhìn từ xa)
#define C_CAM       lv_color_hex(0x9A5209)   // --warn
#define C_CAM_NEN   lv_color_hex(0xFBECDD)   // --warn-wash
#define C_DO        lv_color_hex(0xC4372C)   // --red

// " (ra 23h15 30/11)" từ GIO_RA_BAN "23h15-30.11.2026"; rỗng nếu bản tự build.
static const char *gio_ra_ban() {
  static char b[32] = "";
  const char *g = GIO_RA_BAN;
  if (!b[0] && g[0]) {
    int gio = 0, phut = 0, ngay = 0, thang = 0;
    if (sscanf(g, "%dh%d-%d.%d", &gio, &phut, &ngay, &thang) == 4)
      snprintf(b, sizeof b, " (ra %02dh%02d %02d/%02d)", gio, phut, ngay, thang);
  }
  return b;
}

static lv_obj_t *man_chinh, *man_cho, *man_cai;
static lv_obj_t *l_tieu_de, *l_gio, *l_tieng, *cham_mang;
static lv_obj_t *l_tong, *tag_luot, *l_luot, *l_chan;
static lv_obj_t *the_moi, *l_moi_tien, *l_moi_ten, *l_moi_phu;
static lv_obj_t *dong[4][3], *tag_nb[4], *ke[4];
static lv_obj_t *l_cho_tieu_de, *l_cho, *l_cai_noi_dung, *qr_cai;
static lv_obj_t *bang_tt, *l_tt, *qr_chup, *l_qr, *l_ma;
static uint32_t het_nhay = 0;
static SuKien su_kien = SK_KHONG;
static String qr_cu;

static String tien(int64_t v, bool dau_cong = false) {
  char s[32];
  bool am = v < 0;
  uint64_t u = am ? -v : v;
  char tmp[24];
  int n = snprintf(tmp, sizeof tmp, "%llu", (unsigned long long)u);
  int k = 0;
  if (am) s[k++] = '-'; else if (dau_cong) s[k++] = '+';
  for (int i = 0; i < n; i++) {
    s[k++] = tmp[i];
    if ((n - i - 1) % 3 == 0 && i != n - 1) s[k++] = '.';
  }
  s[k] = 0;
  return String(s) + "đ";
}

static lv_obj_t *nhan(lv_obj_t *cha, const lv_font_t *f, lv_color_t mau, int x, int y, int w = 0) {
  lv_obj_t *l = lv_label_create(cha);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, mau, 0);
  lv_obj_set_pos(l, x, y);
  if (w) {                                     // một dòng, dài quá thì "…"
    lv_obj_set_size(l, w, lv_font_get_line_height(f));
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
  }
  lv_label_set_text(l, "");
  return l;
}

static lv_obj_t *khoi(lv_obj_t *cha, int x, int y, int w, int h, lv_color_t nen, int bo = 6) {
  lv_obj_t *o = lv_obj_create(cha);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_bg_color(o, nen, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(o, 0, 0);
  lv_obj_set_style_radius(o, bo, 0);
  lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

static void cho_xuong_dong(lv_obj_t *l) {     // nhiều dòng, cao theo chữ
  lv_obj_set_height(l, LV_SIZE_CONTENT);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
}

// Tag kiểu Notion: nền xám nhạt, chữ mực, bo 4px, tự co theo chữ.
static lv_obj_t *the_tag(lv_obj_t *cha, int x, int y, const char *chu, lv_obj_t **l_ra = nullptr) {
  lv_obj_t *t = khoi(cha, x, y, LV_SIZE_CONTENT, LV_SIZE_CONTENT, C_TAG, 4);
  lv_obj_set_style_pad_hor(t, 6, 0);
  lv_obj_set_style_pad_ver(t, 1, 0);
  lv_obj_t *l = lv_label_create(t);
  lv_obj_set_style_text_font(l, &font_vn_14, 0);
  lv_obj_set_style_text_color(l, C_CHU, 0);
  lv_label_set_text(l, chu);
  if (l_ra) *l_ra = l;
  return t;
}

static lv_obj_t *man_moi() {
  lv_obj_t *m = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(m, C_NEN, 0);
  lv_obj_set_style_pad_all(m, 0, 0);
  lv_obj_remove_flag(m, LV_OBJ_FLAG_SCROLLABLE);
  return m;
}

// Nút Notion: chính = nền xanh chữ trắng; phụ = nền trắng viền mảnh chữ mực.
static lv_obj_t *nut(lv_obj_t *cha, const char *chu, int x, int y, int w, bool chinh, lv_event_cb_t cb) {
  lv_obj_t *b = lv_button_create(cha);
  lv_obj_set_pos(b, x, y);
  lv_obj_set_size(b, w, 44);
  lv_obj_set_style_bg_color(b, chinh ? C_XANH : C_NEN, 0);
  lv_obj_set_style_bg_color(b, chinh ? lv_color_hex(0x1A62AB) : C_CALLOUT, LV_STATE_PRESSED);
  lv_obj_set_style_border_width(b, chinh ? 0 : 1, 0);
  lv_obj_set_style_border_color(b, C_KE_DAM, 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_radius(b, 6, 0);
  lv_obj_t *l = lv_label_create(b);
  lv_obj_set_style_text_font(l, &font_vn_16b, 0);
  lv_obj_set_style_text_color(l, chinh ? lv_color_white() : C_CHU, 0);
  lv_label_set_text(l, chu);
  lv_obj_center(l);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, nullptr);
  return b;
}

// Thanh độ sáng trên bảng Thông tin: kéo là đổi ngay, thả tay mới lưu.
static void (*ham_do_sang)(int, bool) = nullptr;
static lv_obj_t *tr_sang;
void gd_dat_ham_do_sang(void (*ham)(int phan_tram, bool luu), int hien_tai) {
  ham_do_sang = ham;
  if (tr_sang) lv_slider_set_value(tr_sang, hien_tai, LV_ANIM_OFF);
}
static void keo_sang(lv_event_t *e) {
  if (!ham_do_sang) return;
  bool tha = lv_event_get_code(e) == LV_EVENT_RELEASED;
  ham_do_sang(lv_slider_get_value(tr_sang), tha);
}

static void mo_tt(lv_event_t *) { lv_obj_remove_flag(bang_tt, LV_OBJ_FLAG_HIDDEN); }
static void dong_tt(lv_event_t *) { lv_obj_add_flag(bang_tt, LV_OBJ_FLAG_HIDDEN); }
static void bam_tieng(lv_event_t *e) { su_kien = SK_DOI_TIENG; lv_event_stop_bubbling(e); }
static void bam_xoay(lv_event_t *) { su_kien = SK_XOAY; }
static void bam_wifi(lv_event_t *) { su_kien = SK_CAI_LAI_WIFI; }
static void bam_cap_nhat(lv_event_t *) { su_kien = SK_CAP_NHAT; }

void gd_tao() {
  // ── Màn chính ────────────────────────────────────────────────────────────
  man_chinh = man_moi();
  lv_obj_add_flag(man_chinh, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(man_chinh, mo_tt, LV_EVENT_CLICKED, nullptr);

  // Hàng đầu: tiêu đề · chấm mạng + giờ · nút loa
  l_tieu_de = nhan(man_chinh, &font_vn_16, C_MO, 16, 12, 320);
  lv_label_set_text(l_tieu_de, "Tiền về hôm nay");
  cham_mang = khoi(man_chinh, 356, 19, 8, 8, C_NHAT, LV_RADIUS_CIRCLE);
  l_gio = nhan(man_chinh, &font_vn_16, C_MO, 370, 12);
  l_tieng = lv_label_create(man_chinh);          // vùng chạm rộng quanh biểu tượng
  lv_obj_set_style_text_font(l_tieng, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(l_tieng, C_MO, 0);
  lv_obj_set_style_pad_all(l_tieng, 12, 0);
  lv_obj_set_style_radius(l_tieng, 6, 0);
  lv_obj_set_style_bg_color(l_tieng, C_CALLOUT, LV_STATE_PRESSED);
  lv_obj_set_style_bg_opa(l_tieng, LV_OPA_COVER, LV_STATE_PRESSED);
  lv_obj_set_pos(l_tieng, 428, 1);
  lv_obj_add_flag(l_tieng, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(l_tieng, bam_tieng, LV_EVENT_CLICKED, nullptr);
  lv_label_set_text(l_tieng, LV_SYMBOL_VOLUME_MAX);

  // Tổng — chữ to như tiêu đề trang Notion
  l_tong = nhan(man_chinh, &font_so_56, C_CHU, 13, 38);
  lv_label_set_text(l_tong, "0đ");

  // Hàng tag: "9 lượt" + dòng chẩn đoán nhạt bên phải
  tag_luot = the_tag(man_chinh, 16, 102, "", &l_luot);
  l_chan = nhan(man_chinh, &font_vn_14, C_NHAT, 150, 104, 314);
  lv_obj_set_style_text_align(l_chan, LV_TEXT_ALIGN_RIGHT, 0);
  lv_label_set_text(l_chan, "v" PHIEN_BAN);

  // Callout khoản mới nhất
  the_moi = khoi(man_chinh, 12, 132, 456, 82, C_CALLOUT);
  l_moi_tien = nhan(the_moi, &font_vn_28, C_OK, 14, 6, 428);
  l_moi_ten = nhan(the_moi, &font_vn_16, C_CHU, 14, 40, 428);
  l_moi_phu = nhan(the_moi, &font_vn_14, C_MO, 14, 60, 428);
  lv_label_set_text(l_moi_tien, "Chưa có khoản nào hôm nay");

  // "Database": 4 dòng kẻ mảnh
  for (int i = 0; i < 4; i++) {
    int y = 222 + i * 24;
    ke[i] = khoi(man_chinh, 16, y, 448, 1, C_KE, 0);
    dong[i][0] = nhan(man_chinh, &font_vn_14, C_NHAT, 16, y + 4);
    dong[i][1] = nhan(man_chinh, &font_vn_16b, C_CHU, 62, y + 3, 126);
    tag_nb[i] = the_tag(man_chinh, 196, y + 3, "Nội bộ");
    lv_obj_add_flag(tag_nb[i], LV_OBJ_FLAG_HIDDEN);
    dong[i][2] = nhan(man_chinh, &font_vn_14, C_MO, 196, y + 4, 268);
  }

  // Bảng thông tin, ẩn sẵn — một "trang" Notion phủ lên màn chính
  bang_tt = khoi(man_chinh, 0, 0, 480, 320, C_NEN, 0);
  lv_obj_add_flag(bang_tt, LV_OBJ_FLAG_CLICKABLE);       // nuốt chạm, không lọt xuống màn chính
  lv_obj_t *tt_td = nhan(bang_tt, &font_vn_28, C_CHU, 20, 12);
  lv_label_set_text(tt_td, "Thông tin");
  l_tt = nhan(bang_tt, &font_vn_16, C_CHU, 20, 56, 316);
  cho_xuong_dong(l_tt);
  // QR mở trang chụp màn: quét bằng iPhone rồi chuyển sang Mac (Handoff/AirDrop),
  // hoặc gõ tay địa chỉ ngắn + mã 4 số ghi ngay dưới.
  qr_chup = lv_qrcode_create(bang_tt);
  lv_qrcode_set_size(qr_chup, 112);
  lv_qrcode_set_dark_color(qr_chup, C_CHU);
  lv_qrcode_set_light_color(qr_chup, C_NEN);
  lv_obj_set_pos(qr_chup, 348, 18);
  l_qr = nhan(bang_tt, &font_vn_14, C_MO, 340, 136, 128);
  lv_obj_set_style_text_align(l_qr, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(l_qr, "Mã chụp màn");
  l_ma = nhan(bang_tt, &font_vn_28, C_CHU, 340, 154, 128);
  lv_obj_set_style_text_align(l_ma, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(nhan(bang_tt, &font_vn_14, C_MO, 340, 200, 128), "Độ sáng");
  tr_sang = lv_slider_create(bang_tt);
  lv_obj_set_size(tr_sang, 112, 10);
  lv_obj_set_pos(tr_sang, 346, 230);
  lv_slider_set_range(tr_sang, 10, 100);
  lv_obj_set_ext_click_area(tr_sang, 14);
  lv_obj_set_style_bg_color(tr_sang, C_KE_DAM, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(tr_sang, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(tr_sang, C_XANH, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(tr_sang, C_NEN, LV_PART_KNOB);
  lv_obj_set_style_border_color(tr_sang, C_KE_DAM, LV_PART_KNOB);
  lv_obj_set_style_border_width(tr_sang, 1, LV_PART_KNOB);
  lv_obj_set_style_pad_all(tr_sang, 5, LV_PART_KNOB);
  lv_obj_add_event_cb(tr_sang, keo_sang, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_add_event_cb(tr_sang, keo_sang, LV_EVENT_RELEASED, nullptr);
  nut(bang_tt, "Xoay 180°", 12, 262, 108, false, bam_xoay);
  nut(bang_tt, "Đổi Wi-Fi", 128, 262, 108, false, bam_wifi);
  nut(bang_tt, "Cập nhật", 244, 262, 108, false, bam_cap_nhat);
  nut(bang_tt, "Đóng", 360, 262, 108, true, dong_tt);
  lv_obj_add_flag(bang_tt, LV_OBJ_FLAG_HIDDEN);

  // ── Màn chờ Wi-Fi ────────────────────────────────────────────────────────
  man_cho = man_moi();
  lv_obj_add_flag(man_cho, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(man_cho, bam_wifi, LV_EVENT_CLICKED, nullptr);
  l_cho_tieu_de = nhan(man_cho, &font_vn_28, C_CHU, 24, 40, 432);
  l_cho = nhan(man_cho, &font_vn_20, C_MO, 24, 90, 432);
  cho_xuong_dong(l_cho);

  // ── Màn cài đặt ──────────────────────────────────────────────────────────
  man_cai = man_moi();
  lv_obj_t *t = nhan(man_cai, &font_vn_28, C_CHU, 20, 14);
  lv_label_set_text(t, "Cài đặt màn hình");
  l_cai_noi_dung = nhan(man_cai, &font_vn_16, C_CHU, 20, 58, 256);
  cho_xuong_dong(l_cai_noi_dung);
  qr_cai = lv_qrcode_create(man_cai);
  lv_qrcode_set_size(qr_cai, 160);
  lv_qrcode_set_dark_color(qr_cai, C_CHU);
  lv_qrcode_set_light_color(qr_cai, C_NEN);
  lv_obj_set_pos(qr_cai, 292, 70);
  lv_obj_set_style_border_color(qr_cai, C_KE_DAM, 0);
  lv_obj_set_style_border_width(qr_cai, 1, 0);
  lv_obj_set_style_pad_all(qr_cai, 8, 0);
  lv_obj_set_style_radius(qr_cai, 6, 0);

  lv_screen_load(man_cho);
}

void gd_dang_ket_noi(const String &wifi) {
  lv_label_set_text(l_cho_tieu_de, "Đang vào Wi-Fi…");
  lv_label_set_text_fmt(l_cho, "\"%s\"\n\nQuá 1 phút không vào được thì màn tự mở cài đặt. Chạm vào màn để đổi Wi-Fi ngay.",
                        wifi.c_str());
  lv_screen_load(man_cho);
}

void gd_cai_dat(const String &ten_ap, const String &mk_ap, const char *ly_do) {
  lv_label_set_text_fmt(l_cai_noi_dung,
      "%s\n\n1. Dùng điện thoại quét mã bên phải (hoặc vào Wi-Fi \"%s\", mật khẩu %s).\n"
      "2. Trang cài đặt tự mở (nếu không, vào 192.168.4.1).\n"
      "3. Chọn Wi-Fi Studio, nhập mật khẩu và token, bấm Lưu.",
      ly_do, ten_ap.c_str(), mk_ap.c_str());
  String qr = "WIFI:T:WPA;S:" + ten_ap + ";P:" + mk_ap + ";;";
  lv_qrcode_update(qr_cai, qr.c_str(), qr.length());
  lv_screen_load(man_cai);
}

void gd_bao_loi_cho(const char *chu) {
  lv_label_set_text(l_cho_tieu_de, "Chưa lấy được dữ liệu");
  lv_label_set_text(l_cho, chu);
  if (lv_screen_active() != man_cho) lv_screen_load(man_cho);
}

void gd_trang_thai_mang(bool ok, const char *chu) {
  lv_obj_set_style_bg_color(cham_mang, ok ? C_OK : C_DO, 0);
  lv_label_set_text(l_tieu_de, ok ? "Tiền về hôm nay" : chu);
  lv_obj_set_style_text_color(l_tieu_de, ok ? C_MO : C_DO, 0);
}

void gd_dat_chan(const char *chu) {
  if (strcmp(lv_label_get_text(l_chan), chu) != 0) lv_label_set_text(l_chan, chu);
}

static String dong_phu(const GiaoDich &g) {
  String s = g.gio.length() ? g.gio : String("trước đó");
  if (g.quy.length()) s += " · " + g.quy;
  if (g.noi_bo) s += " · chuyển nội bộ, không cộng vào tổng";
  return s;
}

void gd_cap_nhat(const TrangThai &tt, int moi_idx) {
  if (lv_screen_active() != man_chinh && !mc_dang_mo()) lv_screen_load(man_chinh);   // màn chờ: ở yên
  lv_label_set_text(l_gio, tt.bay_gio.c_str());
  lv_label_set_text(l_tong, tien(tt.tong_hom_nay).c_str());
  String sl = String(tt.so_luot) + " lượt";
  if (tt.tong_co_the_thieu) sl += " · tổng có thể thiếu, đang nạp lại";
  lv_label_set_text(l_luot, sl.c_str());
  lv_obj_set_style_bg_color(tag_luot, tt.tong_co_the_thieu ? C_CAM_NEN : C_TAG, 0);
  lv_obj_set_style_text_color(l_luot, tt.tong_co_the_thieu ? C_CAM : C_CHU, 0);

  if (tt.n == 0) {
    lv_label_set_text(l_moi_tien, "Chưa có khoản nào");
    lv_obj_set_style_text_color(l_moi_tien, C_NHAT, 0);
    lv_label_set_text(l_moi_ten, "");
    lv_label_set_text(l_moi_phu, "");
  } else {
    const GiaoDich &g = tt.gd[0];
    lv_label_set_text(l_moi_tien, tien(g.so_tien, true).c_str());
    String ten = g.nguoi_gui.length() ? g.nguoi_gui + " · " + g.noi_dung : g.noi_dung;
    lv_label_set_text(l_moi_ten, ten.c_str());
    lv_label_set_text(l_moi_phu, dong_phu(g).c_str());
    lv_obj_set_style_text_color(l_moi_tien, g.noi_bo ? C_MO : C_OK, 0);
  }
  for (int i = 0; i < 4; i++) {
    int k = i + 1;
    bool co = k < tt.n;
    if (co) lv_obj_remove_flag(ke[i], LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(ke[i], LV_OBJ_FLAG_HIDDEN);
    if (!co) {
      for (int c = 0; c < 3; c++) lv_label_set_text(dong[i][c], "");
      lv_obj_add_flag(tag_nb[i], LV_OBJ_FLAG_HIDDEN);
      continue;
    }
    const GiaoDich &g = tt.gd[k];
    lv_label_set_text(dong[i][0], g.gio.length() ? g.gio.c_str() : "—");
    lv_label_set_text(dong[i][1], tien(g.so_tien, true).c_str());
    lv_label_set_text(dong[i][2], g.noi_dung.c_str());
    lv_obj_set_style_text_color(dong[i][1], g.noi_bo ? C_NHAT : C_CHU, 0);
    int lech = g.noi_bo ? 64 : 0;            // chừa chỗ cho tag "Nội bộ"
    if (g.noi_bo) lv_obj_remove_flag(tag_nb[i], LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(tag_nb[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_x(dong[i][2], 196 + lech);
    lv_obj_set_width(dong[i][2], 268 - lech);
  }
  if (moi_idx >= 0) {
    lv_obj_set_style_bg_color(the_moi, C_OK_NEN, 0);
    het_nhay = millis() + 8000;
  }
}

void gd_tick() {
  if (het_nhay && (int32_t)(millis() - het_nhay) > 0) {
    lv_obj_set_style_bg_color(the_moi, C_CALLOUT, 0);
    het_nhay = 0;
  }
}

void gd_dat_thong_tin(const ThongTin &t) {
  lv_label_set_text_fmt(l_tt,
      "Phiên bản %s%s · %s\nWi-Fi %s (%d dBm) · IP %s\nÂm thanh %s · Cảm ứng %s\n\nChụp màn: %s + mã bên phải.",
      PHIEN_BAN, gio_ra_ban(), t.cap_nhat.c_str(), t.wifi.c_str(), t.rssi, t.ip.c_str(), t.codec.c_str(), t.cam_ung.c_str(), t.chup_ngan.c_str());
  // Dòng "Cập nhật" có thể dài (lỗi TLS, ghi chú crash): chữ nhỏ lại cho khỏi tràn xuống nút.
  lv_obj_set_style_text_font(l_tt, t.cap_nhat.length() > 40 ? &font_vn_14 : &font_vn_16, 0);
  if (t.chup != qr_cu) {                       // QR chỉ dựng lại khi link đổi
    qr_cu = t.chup;
    lv_qrcode_update(qr_chup, t.chup.c_str(), t.chup.length());
  }
  lv_label_set_text(l_ma, t.chup_ma.c_str());
}

// Thanh tiến trình tải bản mới (tạo lần đầu dùng, nằm dưới màn chờ).
static lv_obj_t *thanh_cn, *l_phan_tram;
void gd_tien_do_cap_nhat(int phan_tram) {
  if (!thanh_cn) {
    thanh_cn = lv_bar_create(man_cho);
    lv_obj_set_size(thanh_cn, 432, 10);
    lv_obj_set_pos(thanh_cn, 24, 262);
    lv_obj_set_style_bg_color(thanh_cn, C_KE_DAM, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(thanh_cn, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(thanh_cn, C_XANH, LV_PART_INDICATOR);
    lv_obj_set_style_radius(thanh_cn, 5, LV_PART_MAIN);
    lv_obj_set_style_radius(thanh_cn, 5, LV_PART_INDICATOR);
    l_phan_tram = nhan(man_cho, &font_vn_16b, C_CHU, 24, 282, 432);
  }
  lv_obj_clear_flag(thanh_cn, LV_OBJ_FLAG_HIDDEN);
  lv_obj_clear_flag(l_phan_tram, LV_OBJ_FLAG_HIDDEN);
  lv_bar_set_value(thanh_cn, phan_tram, LV_ANIM_OFF);
  lv_label_set_text_fmt(l_phan_tram, "Đã tải %d%%", phan_tram);
  lv_refr_now(nullptr);
}

void gd_bao_cap_nhat(const char *tieu_de, const char *chu) {
  lv_obj_add_flag(bang_tt, LV_OBJ_FLAG_HIDDEN);
  lv_label_set_text(l_cho_tieu_de, tieu_de);
  lv_label_set_text(l_cho, chu);
  lv_screen_load(man_cho);
  lv_refr_now(nullptr);                        // vẽ ngay: bước sau chặn vòng lặp vài chục giây
}

bool gd_o_man_chinh() { return lv_screen_active() == man_chinh && lv_obj_has_flag(bang_tt, LV_OBJ_FLAG_HIDDEN); }
void gd_ve_man_chinh() { lv_screen_load(man_chinh); }

SuKien gd_su_kien() { SuKien s = su_kien; su_kien = SK_KHONG; return s; }

void gd_dat_im_lang(bool im) { lv_label_set_text(l_tieng, im ? LV_SYMBOL_MUTE : LV_SYMBOL_VOLUME_MAX); }
