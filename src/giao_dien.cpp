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

// ── Kiểu ESSENSE Gray (2.0) cho màn chính / Cài đặt / Hệ thống ─────────────────
#define E_NEN   lv_color_hex(0xDDDDDD)
#define E_MUC   lv_color_hex(0x42423F)
#define E_SO    lv_color_hex(0x222221)
#define E_MO    lv_color_hex(0x7C7C78)
#define E_KE    lv_color_hex(0xEEEEEC)
#define E_XANH  lv_color_hex(0x3A7553)
LV_FONT_DECLARE(font_vn_11);
LV_FONT_DECLARE(font_vn_12b);
LV_FONT_DECLARE(font_tien_28b);
LV_FONT_DECLARE(font_td_26b);
extern "C" const lv_image_dsc_t app_quy_52, app_lich_52, app_cai_dat_52, app_don_hang_52, app_hoa_don_52,
    app_thoi_tiet_52, app_den_52, app_he_thong_52, app_cai_dat_30, app_den_30, app_don_hang_30,
    app_thoi_tiet_30, app_he_thong_30;

static lv_obj_t *man_cd, *the_tien, *l_toast, *l_tieng_cd, *l_wifi_cd, *l_cn_cd;
static uint32_t het_toast = 0;
static const int SO_DONG = 6;

static void bong_nhe(lv_obj_t *o, int rong, int y, lv_opa_t opa) {
  lv_obj_set_style_shadow_color(o, E_MUC, 0);
  lv_obj_set_style_shadow_width(o, rong, 0);
  lv_obj_set_style_shadow_offset_y(o, y, 0);
  lv_obj_set_style_shadow_opa(o, opa, 0);
}

// Viên thuốc bấm được (nút "Chờ", loa): nền trắng, bo tròn, tối đi khi nhấn.
static lv_obj_t *vien(lv_obj_t *cha, int x, int y, int w, int h, lv_event_cb_t cb) {
  lv_obj_t *o = khoi(cha, x, y, w, h, lv_color_white(), h / 2);
  lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(o, 8);
  lv_obj_set_style_bg_color(o, lv_color_hex(0xEEEEEC), LV_STATE_PRESSED);
  bong_nhe(o, 6, 1, 30);
  lv_obj_add_event_cb(o, cb, LV_EVENT_CLICKED, nullptr);
  return o;
}

static void toast(const char *chu) {
  lv_label_set_text(l_toast, chu);
  lv_obj_remove_flag(l_toast, LV_OBJ_FLAG_HIDDEN);
  het_toast = millis() + 2000;
}

static void mo_tt(lv_event_t *) { lv_obj_remove_flag(bang_tt, LV_OBJ_FLAG_HIDDEN); }
static void dong_tt(lv_event_t *) { lv_obj_add_flag(bang_tt, LV_OBJ_FLAG_HIDDEN); }
static void bam_tieng(lv_event_t *e) { su_kien = SK_DOI_TIENG; lv_event_stop_bubbling(e); }
static void bam_xoay(lv_event_t *) { su_kien = SK_XOAY; }
static void bam_wifi(lv_event_t *) { su_kien = SK_CAI_LAI_WIFI; }
static void bam_cap_nhat(lv_event_t *) { su_kien = SK_CAP_NHAT; }
static void bam_cho(lv_event_t *) { su_kien = SK_MAN_CHO; }
static void mo_cd(lv_event_t *) { lv_screen_load(man_cd); }
static void ve_chinh(lv_event_t *) { lv_screen_load(man_chinh); }
static void sap_co(lv_event_t *e) {
  char b[48];
  snprintf(b, sizeof b, "%s: sắp có", (const char *)lv_event_get_user_data(e));
  toast(b);
}

// Một ô app: icon 52 px bo góc + nhãn dưới.
static void o_app(int i, const lv_image_dsc_t *icon, const char *ten, lv_event_cb_t cb) {
  int c = i % 3, r = i / 3, x = 236 + c * 76, y = 40 + r * 88;
  lv_obj_t *o = khoi(man_chinh, x, y, 76, 80, E_NEN, 12);
  lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0);
  lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_opa(o, LV_OPA_20, LV_STATE_PRESSED);
  lv_obj_set_style_bg_color(o, lv_color_white(), LV_STATE_PRESSED);
  lv_obj_add_event_cb(o, cb, LV_EVENT_CLICKED, (void *)ten);
  lv_obj_t *im = lv_image_create(o);
  lv_image_set_src(im, icon);
  lv_obj_set_pos(im, 12, 2);
  bong_nhe(im, 8, 2, 40);
  lv_obj_t *l = nhan(o, &font_vn_11, E_MUC, 0, 60, 76);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(l, ten);
}

static lv_obj_t *the_ten[SO_DONG], *the_so[SO_DONG], *the_ke[SO_DONG];

// Một hàng Cài đặt kiểu iOS: icon 30 + tên + giá trị xám "›" (hoặc thanh trượt).
static lv_obj_t *hang_cd(lv_obj_t *nhom, int i, const lv_image_dsc_t *icon, const char *ten, lv_event_cb_t cb, lv_obj_t **gia_tri) {
  int y = i * 46;
  lv_obj_t *h = khoi(nhom, 0, y, 448, 46, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(h, LV_OPA_TRANSP, 0);
  if (cb) {
    lv_obj_add_flag(h, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(h, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(h, lv_color_hex(0xEEEEEC), LV_STATE_PRESSED);
    lv_obj_add_event_cb(h, cb, LV_EVENT_CLICKED, nullptr);
  }
  if (i) khoi(h, 54, 0, 394, 1, E_KE, 0);
  lv_obj_t *im = lv_image_create(h);
  lv_image_set_src(im, icon);
  lv_obj_set_pos(im, 12, 8);
  lv_obj_t *l = nhan(h, &font_vn_16, E_SO, 54, 13);
  lv_label_set_text(l, ten);
  if (gia_tri) {
    *gia_tri = nhan(h, &font_vn_14, E_MO, 200, 14, 234);
    lv_obj_set_style_text_align(*gia_tri, LV_TEXT_ALIGN_RIGHT, 0);
  }
  return h;
}

void gd_tao() {
  // ── Màn chính (2.0): đầu màn · thẻ tiền về hôm nay (trái) · lưới app 3×3 (phải) ──
  man_chinh = man_moi();
  lv_obj_set_style_bg_color(man_chinh, E_NEN, 0);

  l_gio = nhan(man_chinh, &font_vn_12b, E_MUC, 16, 9);
  cham_mang = khoi(man_chinh, 62, 13, 6, 6, C_NHAT, LV_RADIUS_CIRCLE);
  l_chan = nhan(man_chinh, &font_vn_11, E_MO, 76, 10, 250);
  lv_label_set_text(l_chan, "v" PHIEN_BAN);
  lv_obj_t *nut_tieng = vien(man_chinh, 362, 5, 34, 22, bam_tieng);
  l_tieng = lv_label_create(nut_tieng);
  lv_obj_set_style_text_font(l_tieng, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(l_tieng, E_MUC, 0);
  lv_obj_center(l_tieng);
  lv_label_set_text(l_tieng, LV_SYMBOL_VOLUME_MAX);
  lv_obj_t *nut_cho = vien(man_chinh, 404, 5, 60, 22, bam_cho);
  lv_obj_t *l_cho_nut = nhan(nut_cho, &font_vn_12b, E_MUC, 0, 0);
  lv_label_set_text(l_cho_nut, "Chờ");
  lv_obj_center(l_cho_nut);

  the_tien = khoi(man_chinh, 16, 38, 208, 266, lv_color_white(), 22);
  bong_nhe(the_tien, 16, 3, 45);
  the_moi = the_tien;                          // nháy xanh khi có khoản mới
  l_tieu_de = nhan(the_tien, &font_vn_14, E_MO, 16, 14, 176);
  lv_label_set_text(l_tieu_de, "Tiền về hôm nay");
  l_tong = nhan(the_tien, &font_tien_28b, E_SO, 15, 34, 180);
  lv_label_set_text(l_tong, "0đ");
  l_luot = nhan(the_tien, &font_vn_11, E_MO, 16, 70, 176);
  for (int i = 0; i < SO_DONG; i++) {
    int y = 96 + i * 28;
    the_ke[i] = khoi(the_tien, 16, y - 7, 176, 1, E_KE, 0);
    the_ten[i] = nhan(the_tien, &font_vn_14, E_MUC, 16, y, 84);
    the_so[i] = nhan(the_tien, &font_vn_12b, E_XANH, 100, y + 1, 92);
    lv_obj_set_style_text_align(the_so[i], LV_TEXT_ALIGN_RIGHT, 0);
  }

  o_app(0, &app_den_52, "Đèn", sap_co);
  o_app(1, &app_cai_dat_52, "Cài đặt", mo_cd);
  o_app(2, &app_quy_52, "Quỹ", sap_co);
  o_app(3, &app_lich_52, "Lịch", sap_co);
  o_app(4, &app_don_hang_52, "Đơn hàng", sap_co);
  o_app(5, &app_hoa_don_52, "Hoá đơn", sap_co);
  o_app(6, &app_thoi_tiet_52, "Thời tiết", bam_cho);
  o_app(7, &app_he_thong_52, "Hệ thống", mo_tt);

  l_toast = nhan(man_chinh, &font_vn_12b, lv_color_white(), 0, 0);
  lv_obj_set_style_bg_color(l_toast, E_MUC, 0);
  lv_obj_set_style_bg_opa(l_toast, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(l_toast, 12, 0);
  lv_obj_set_style_pad_hor(l_toast, 14, 0);
  lv_obj_set_style_pad_ver(l_toast, 5, 0);
  lv_obj_align(l_toast, LV_ALIGN_BOTTOM_MID, 114, -10);
  lv_obj_add_flag(l_toast, LV_OBJ_FLAG_HIDDEN);

  // ── Hệ thống (app): thông tin + QR chụp màn, phủ lên màn chính ──
  bang_tt = khoi(man_chinh, 0, 0, 480, 320, E_NEN, 0);
  lv_obj_add_flag(bang_tt, LV_OBJ_FLAG_CLICKABLE);       // nuốt chạm, không lọt xuống màn chính
  lv_obj_t *tt_ve = nhan(bang_tt, &font_vn_14, C_XANH, 16, 10);
  lv_label_set_text(tt_ve, "‹ Màn chính");
  lv_obj_add_flag(tt_ve, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(tt_ve, 10);
  lv_obj_add_event_cb(tt_ve, dong_tt, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *tt_td = nhan(bang_tt, &font_td_26b, E_SO, 16, 30);
  lv_label_set_text(tt_td, "Hệ thống");
  lv_obj_t *tt_nhom = khoi(bang_tt, 16, 72, 448, 232, lv_color_white(), 14);
  l_tt = nhan(tt_nhom, &font_vn_14, E_SO, 16, 14, 290);
  cho_xuong_dong(l_tt);
  // QR mở trang chụp màn: quét bằng iPhone rồi chuyển sang Mac, hoặc gõ tay địa chỉ + mã 4 số.
  qr_chup = lv_qrcode_create(tt_nhom);
  lv_qrcode_set_size(qr_chup, 112);
  lv_qrcode_set_dark_color(qr_chup, E_SO);
  lv_qrcode_set_light_color(qr_chup, lv_color_white());
  lv_obj_set_pos(qr_chup, 320, 16);
  l_qr = nhan(tt_nhom, &font_vn_11, E_MO, 312, 134, 128);
  lv_obj_set_style_text_align(l_qr, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(l_qr, "Mã chụp màn");
  l_ma = nhan(tt_nhom, &font_vn_28, E_SO, 312, 150, 128);
  lv_obj_set_style_text_align(l_ma, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_add_flag(bang_tt, LV_OBJ_FLAG_HIDDEN);

  // ── Cài đặt (app) kiểu danh sách iOS ──
  man_cd = man_moi();
  lv_obj_set_style_bg_color(man_cd, E_NEN, 0);
  lv_obj_t *cd_ve = nhan(man_cd, &font_vn_14, C_XANH, 16, 10);
  lv_label_set_text(cd_ve, "‹ Màn chính");
  lv_obj_add_flag(cd_ve, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(cd_ve, 10);
  lv_obj_add_event_cb(cd_ve, ve_chinh, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *cd_td = nhan(man_cd, &font_td_26b, E_SO, 16, 30);
  lv_label_set_text(cd_td, "Cài đặt");
  lv_obj_t *nhom = khoi(man_cd, 16, 72, 448, 230, lv_color_white(), 14);
  lv_obj_set_style_clip_corner(nhom, true, 0);
  hang_cd(nhom, 0, &app_cai_dat_30, "Độ sáng", nullptr, nullptr);
  tr_sang = lv_slider_create(nhom);
  lv_obj_set_size(tr_sang, 150, 6);
  lv_obj_set_pos(tr_sang, 448 - 16 - 150, 20);
  lv_slider_set_range(tr_sang, 10, 100);
  lv_obj_set_ext_click_area(tr_sang, 16);
  lv_obj_set_style_bg_color(tr_sang, lv_color_hex(0xE3E3E1), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(tr_sang, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(tr_sang, E_MUC, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(tr_sang, lv_color_white(), LV_PART_KNOB);
  lv_obj_set_style_pad_all(tr_sang, 7, LV_PART_KNOB);
  lv_obj_set_style_shadow_width(tr_sang, 6, LV_PART_KNOB);
  lv_obj_set_style_shadow_opa(tr_sang, 60, LV_PART_KNOB);
  lv_obj_set_style_shadow_color(tr_sang, E_MUC, LV_PART_KNOB);
  lv_obj_add_event_cb(tr_sang, keo_sang, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_add_event_cb(tr_sang, keo_sang, LV_EVENT_RELEASED, nullptr);
  hang_cd(nhom, 1, &app_den_30, "Âm thanh", bam_tieng, &l_tieng_cd);
  lv_obj_t *l_xoay;
  hang_cd(nhom, 2, &app_don_hang_30, "Xoay màn hình", bam_xoay, &l_xoay);
  lv_label_set_text(l_xoay, "Lật 180°  ›");
  hang_cd(nhom, 3, &app_thoi_tiet_30, "Wi-Fi", bam_wifi, &l_wifi_cd);
  hang_cd(nhom, 4, &app_he_thong_30, "Cập nhật", bam_cap_nhat, &l_cn_cd);
  lv_label_set_text(l_cn_cd, "v" PHIEN_BAN "  ›");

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
  lv_obj_t *dang = lv_screen_active();
  if (dang != man_chinh && dang != man_cd && !mc_dang_mo()) lv_screen_load(man_chinh);   // màn chờ/Cài đặt: ở yên
  lv_label_set_text(l_gio, tt.bay_gio.c_str());
  lv_label_set_text(l_tong, tien(tt.tong_hom_nay).c_str());
  String sl = String(tt.so_luot) + " lượt";
  if (tt.tong_co_the_thieu) sl += " · tổng có thể thiếu";
  else if (tt.n && tt.gd[0].gio.length()) sl += " · mới nhất " + tt.gd[0].gio;
  lv_label_set_text(l_luot, sl.c_str());
  lv_obj_set_style_text_color(l_luot, tt.tong_co_the_thieu ? C_CAM : E_MO, 0);
  for (int i = 0; i < SO_DONG; i++) {
    bool co = i < tt.n;
    if (i == 0 || co) lv_obj_remove_flag(the_ke[i], LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(the_ke[i], LV_OBJ_FLAG_HIDDEN);
    if (!co) {
      lv_obj_set_width(the_ten[i], i == 0 ? 176 : 84);
      lv_label_set_text(the_ten[i], i == 0 ? "Chưa có khoản nào" : "");
      lv_obj_set_style_text_color(the_ten[i], i == 0 ? E_MO : E_MUC, 0);
      lv_label_set_text(the_so[i], "");
      continue;
    }
    const GiaoDich &g = tt.gd[i];
    String ten = g.nguoi_gui.length() ? g.nguoi_gui : g.noi_dung;
    if (!ten.length()) ten = g.gio;
    lv_obj_set_width(the_ten[i], 84);
    lv_label_set_text(the_ten[i], ten.c_str());
    lv_obj_set_style_text_color(the_ten[i], E_MUC, 0);
    lv_label_set_text(the_so[i], tien(g.so_tien, true).c_str());
    lv_obj_set_style_text_color(the_so[i], g.noi_bo ? E_MO : E_XANH, 0);   // nội bộ: xám, không cộng
  }
  if (moi_idx >= 0) {
    lv_obj_set_style_bg_color(the_moi, C_OK_NEN, 0);
    het_nhay = millis() + 8000;
  }
}

void gd_tick() {
  if (het_nhay && (int32_t)(millis() - het_nhay) > 0) {
    lv_obj_set_style_bg_color(the_moi, lv_color_white(), 0);
    het_nhay = 0;
  }
  if (het_toast && (int32_t)(millis() - het_toast) > 0) {
    lv_obj_add_flag(l_toast, LV_OBJ_FLAG_HIDDEN);
    het_toast = 0;
  }
}

void gd_dat_thong_tin(const ThongTin &t) {
  lv_label_set_text_fmt(l_tt,
      "Phiên bản %s%s\n%s\n\nWi-Fi %s (%d dBm)\nIP %s\nÂm thanh %s · Cảm ứng %s\n\nChụp màn: %s + mã bên phải.",
      PHIEN_BAN, gio_ra_ban(), t.cap_nhat.c_str(), t.wifi.c_str(), t.rssi, t.ip.c_str(), t.codec.c_str(), t.cam_ung.c_str(), t.chup_ngan.c_str());
  // Dòng "Cập nhật" có thể dài (lỗi TLS, ghi chú crash): chữ nhỏ lại cho khỏi tràn xuống nút.
  lv_label_set_text_fmt(l_wifi_cd, "%s  ›", t.wifi.c_str());
  lv_label_set_text_fmt(l_cn_cd, "v%s · %s  ›", PHIEN_BAN, t.cap_nhat.c_str());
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

void gd_mo_cd() { lv_screen_load(man_cd); }
bool gd_o_man_chinh_thuc() { return lv_screen_active() == man_chinh; }
bool gd_o_man_chinh() { return lv_screen_active() == man_chinh && lv_obj_has_flag(bang_tt, LV_OBJ_FLAG_HIDDEN); }
void gd_ve_man_chinh() { lv_screen_load(man_chinh); }

SuKien gd_su_kien() { SuKien s = su_kien; su_kien = SK_KHONG; return s; }

void gd_dat_im_lang(bool im) {
  lv_label_set_text(l_tieng, im ? LV_SYMBOL_MUTE : LV_SYMBOL_VOLUME_MAX);
  if (l_tieng_cd) lv_label_set_text(l_tieng_cd, im ? "Tắt  ›" : "Ting khi có tiền  ›");
}
