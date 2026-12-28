// Giao diện màn ngang 480×320, ngôn ngữ Notion (bản sáng), cùng bảng màu với các trang
// nội bộ trên web (30/11/2026). Màu rgba của web đã trộn sẵn lên nền trắng. Chữ: Inter.
#include "giao_dien.h"
#include "cau_hinh.h"
#include "man_cho.h"
#include "man_app.h"
#include "man_den.h"
#include "chon_wifi.h"
#include "man_qr.h"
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
  if (am) { memcpy(s + k, "\xE2\x88\x92", 3); k += 3; }   // "−" (U+2212), font_vn_12b có
  else if (dau_cong) s[k++] = '+';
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
#define E_RA    lv_color_hex(0xB5483B)   // tiền ra (2.3.0): đỏ gạch dịu, cùng độ đậm với xanh
LV_FONT_DECLARE(font_vn_11);
LV_FONT_DECLARE(font_vn_12b);
LV_FONT_DECLARE(font_tien_28b);
LV_FONT_DECLARE(font_td_26b);
extern "C" const lv_image_dsc_t app_quy_52, app_lich_52, app_cai_dat_52, app_don_hang_52, app_hoa_don_52,
    app_thoi_tiet_52, app_den_52, app_he_thong_52, app_cai_dat_30, app_den_30, app_don_hang_30,
    app_thoi_tiet_30, app_he_thong_30, app_am_luong_30, app_chup_man_52, app_kho_52, wifi_1, wifi_2, wifi_3;

static lv_obj_t *man_cd, *the_tien, *l_toast, *l_tieng_cd, *l_wifi_cd, *l_cn_cd, *i_wifi_nen, *i_wifi, *bang_chup, *tr_am;
static uint32_t het_toast = 0;
static const int SO_DONG = 6;
static const int THE_Y0 = 102, THE_DONG = 27;   // dòng đầu + bước dòng trên thẻ tiền về (2.7.0: 96/28)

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

void gd_toast(const char *chu, uint32_t ms) {
  lv_label_set_text(l_toast, chu);
  lv_obj_remove_flag(l_toast, LV_OBJ_FLAG_HIDDEN);
  het_toast = millis() + ms;
}
static void toast(const char *chu) { gd_toast(chu, 2000); }

static void mo_tt(lv_event_t *) { lv_obj_remove_flag(bang_tt, LV_OBJ_FLAG_HIDDEN); }
static void dong_tt(lv_event_t *) { lv_obj_add_flag(bang_tt, LV_OBJ_FLAG_HIDDEN); }
static void bam_tieng(lv_event_t *e) { su_kien = SK_DOI_TIENG; lv_event_stop_bubbling(e); }
static void bam_xoay(lv_event_t *) { su_kien = SK_XOAY; }
static void bam_wifi(lv_event_t *) { su_kien = SK_CAI_LAI_WIFI; }
static void bam_cap_nhat(lv_event_t *) { su_kien = SK_CAP_NHAT; }
static void bam_cho(lv_event_t *) { su_kien = SK_MAN_CHO; }
static void mo_chup(lv_event_t *) { lv_obj_remove_flag(bang_chup, LV_OBJ_FLAG_HIDDEN); }
static void dong_chup(lv_event_t *) { lv_obj_add_flag(bang_chup, LV_OBJ_FLAG_HIDDEN); }
static void bam_huy_cai(lv_event_t *) { su_kien = SK_HUY_CAI; }
static void (*ham_am_luong)(int, bool) = nullptr;
static void keo_am(lv_event_t *e) {
  if (ham_am_luong) ham_am_luong(lv_slider_get_value(tr_am), lv_event_get_code(e) == LV_EVENT_RELEASED);
}
static void mo_cd(lv_event_t *) { lv_screen_load(man_cd); }

// ── Cài đặt › Wi-Fi (2.2.0): các mạng đã lưu, chạm để chuyển ──
static lv_obj_t *bang_wifi, *wf_nhom, *wf_hang[4], *wf_ten[4], *wf_phai[4], *wf_xoa[4], *wf_them;
static int wifi_so = 0;
static void mo_wifi(lv_event_t *) { lv_obj_remove_flag(bang_wifi, LV_OBJ_FLAG_HIDDEN); }
static void dong_wifi(lv_event_t *) { lv_obj_add_flag(bang_wifi, LV_OBJ_FLAG_HIDDEN); }
static void chon_wifi(lv_event_t *e) {
  int i = (intptr_t)lv_event_get_user_data(e);
  if (i == 0) return;                          // đang dùng rồi
  wifi_so = i; su_kien = SK_CHON_WIFI;
}
static void xoa_wifi(lv_event_t *e) {
  wifi_so = (intptr_t)lv_event_get_user_data(e); su_kien = SK_XOA_WIFI;
  lv_event_stop_bubbling(e);
}
static void them_wifi(lv_event_t *) { su_kien = SK_CAI_LAI_WIFI; }
int gd_wifi_so() { return wifi_so; }

// ── Cài đặt › Quầy (3.0.0): deskbot hiện QR thanh toán của đơn lập ở quầy nào ──
static lv_obj_t *bang_quay, *q_nhom, *q_hang[6], *q_ten[6], *q_phai[6], *q_goi_y, *l_quay_cd;
static int quay_so = 0;
static void mo_quay(lv_event_t *) { lv_obj_remove_flag(bang_quay, LV_OBJ_FLAG_HIDDEN); }
static void dong_quay(lv_event_t *) { lv_obj_add_flag(bang_quay, LV_OBJ_FLAG_HIDDEN); }
static void chon_quay(lv_event_t *e) { quay_so = (intptr_t)lv_event_get_user_data(e); su_kien = SK_CHON_QUAY; }
int gd_quay_so() { return quay_so; }
static void ve_chinh(lv_event_t *) { lv_screen_load(man_chinh); }
static void mo_quy(lv_event_t *) { ma_mo("quy", "Quỹ", true); }
static void mo_don(lv_event_t *) { ma_mo("don-hang", "Đơn hàng", false); }
static void mo_hoa_don(lv_event_t *) { ma_mo("hoa-don", "Hoá đơn", false); }
static void mo_kho(lv_event_t *) { ma_mo("kho", "Kho", false); }
static void mo_he_thong(lv_event_t *) { ma_mo("he-thong", "Hệ thống", false); }
// Lịch (2.9.0): họp + hạn task/dự án + hội chợ 7 ngày tới, sidebot đọc Notion (app `lich`).
static void mo_lich(lv_event_t *) { ma_mo("lich", "Lịch", false); }

// ── Chấm "Hệ thống" góc trái thanh trên (2.6.0) ──
// Viên trắng nhỏ: chấm màu + một câu sidebot tóm tắt ("Hệ thống ổn" / "Matebot: Không phản hồi").
// Chạm = mở app Hệ thống. Sidebot cũ không gửi `he_thong` → ẩn.
static lv_obj_t *p_ht, *p_ht_cham, *p_ht_chu;
static void tao_cham_he_thong() {
  p_ht = khoi(man_chinh, 16, 8, LV_SIZE_CONTENT, 22, lv_color_white(), 11);
  lv_obj_set_flex_flow(p_ht, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(p_ht, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_left(p_ht, 9, 0);
  lv_obj_set_style_pad_right(p_ht, 10, 0);
  lv_obj_set_style_pad_column(p_ht, 6, 0);
  lv_obj_add_flag(p_ht, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(p_ht, 8);
  lv_obj_set_style_bg_color(p_ht, lv_color_hex(0xEEEEEC), LV_STATE_PRESSED);
  bong_nhe(p_ht, 6, 1, 30);
  lv_obj_add_event_cb(p_ht, mo_he_thong, LV_EVENT_CLICKED, nullptr);
  p_ht_cham = khoi(p_ht, 0, 0, 8, 8, C_OK, 4);
  p_ht_chu = lv_label_create(p_ht);
  lv_obj_set_style_text_font(p_ht_chu, &font_vn_11, 0);
  lv_obj_set_style_text_color(p_ht_chu, E_MUC, 0);
  lv_label_set_text(p_ht_chu, "");
  lv_obj_add_flag(p_ht, LV_OBJ_FLAG_HIDDEN);
}
static void dat_cham_he_thong(const String &mau, const String &chu) {
  if (!mau.length()) { lv_obj_add_flag(p_ht, LV_OBJ_FLAG_HIDDEN); return; }
  lv_color_t m = mau == "loi" ? C_DO : mau == "cho" ? C_CAM : C_OK;
  lv_obj_set_style_bg_color(p_ht_cham, m, 0);
  lv_obj_set_style_text_color(p_ht_chu, mau == "ok" ? E_MUC : m, 0);
  lv_label_set_text(p_ht_chu, chu.c_str());
  lv_obj_remove_flag(p_ht, LV_OBJ_FLAG_HIDDEN);
}
static void mo_den(lv_event_t *) { md_mo(); }
[[maybe_unused]] static void sap_co(lv_event_t *e) {   // ô app chưa làm: "…: sắp có"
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
  lv_obj_set_style_radius(im, 12, 0);          // bóng bo theo icon (2.0.2 bóng vuông → icon như ô vuông)
  bong_nhe(im, 8, 2, 40);
  lv_obj_t *l = nhan(o, &font_vn_11, E_MUC, 0, 60, 76);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(l, ten);
}

static lv_obj_t *the_ten[SO_DONG], *the_so[SO_DONG], *the_ke[SO_DONG], *the_cham[SO_DONG];
static String the_id[SO_DONG];       // id Casso từng dòng: chạm → chi tiết (2.4.0)
static bool the_ra[SO_DONG];
static void mo_gd(lv_event_t *e) {
  int i = (int)(intptr_t)lv_event_get_user_data(e);
  if (i < 0 || i >= SO_DONG || !the_id[i].length()) return;
  String ten = "gd-" + the_id[i];
  ma_mo(ten.c_str(), the_ra[i] ? "Khoản chi" : "Tiền về", true);
}

// Một hàng Cài đặt kiểu iOS: icon 30 + tên + giá trị xám "›" (hoặc thanh trượt).
static const int HH = 40;   // cao một hàng Cài đặt (6 hàng vừa màn 320)
static lv_obj_t *hang_cd(lv_obj_t *nhom, int i, const lv_image_dsc_t *icon, const char *ten, lv_event_cb_t cb, lv_obj_t **gia_tri) {
  int y = i * HH;
  lv_obj_t *h = khoi(nhom, 0, y, 448, HH, lv_color_white(), 0);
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
  lv_obj_set_pos(im, 12, (HH - 30) / 2);
  lv_obj_t *l = nhan(h, &font_vn_16, E_SO, 54, (HH - 20) / 2);
  lv_label_set_text(l, ten);
  if (gia_tri) {
    *gia_tri = nhan(h, &font_vn_14, E_MO, 200, (HH - 18) / 2 + 1, 234);
    lv_obj_set_style_text_align(*gia_tri, LV_TEXT_ALIGN_RIGHT, 0);
  }
  return h;
}

static void kieu_truot(lv_obj_t *t) {
  lv_obj_set_style_bg_color(t, lv_color_hex(0xE3E3E1), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(t, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(t, E_MUC, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(t, lv_color_white(), LV_PART_KNOB);
  lv_obj_set_style_pad_all(t, 7, LV_PART_KNOB);
  lv_obj_set_style_shadow_width(t, 6, LV_PART_KNOB);
  lv_obj_set_style_shadow_opa(t, 60, LV_PART_KNOB);
  lv_obj_set_style_shadow_color(t, E_MUC, LV_PART_KNOB);
}

void gd_tao() {
  // ── Màn chính (2.0): đầu màn · thẻ tiền về hôm nay (trái) · lưới app 3×3 (phải) ──
  man_chinh = man_moi();
  lv_obj_set_style_bg_color(man_chinh, E_NEN, 0);

  // Thanh trên kiểu macOS: Wi-Fi rồi giờ, sát góc phải. Phiên bản nằm trong Cài đặt.
  l_gio = nhan(man_chinh, &font_vn_12b, E_MUC, 480 - 16 - 44, 10, 44);
  lv_obj_set_style_text_align(l_gio, LV_TEXT_ALIGN_RIGHT, 0);
  l_chan = nhan(man_chinh, &font_vn_12b, E_MO, 0, 0, 1);   // giữ cho gd_dat_chan, không hiện
  lv_obj_add_flag(l_chan, LV_OBJ_FLAG_HIDDEN);
  i_wifi_nen = lv_image_create(man_chinh);
  lv_image_set_src(i_wifi_nen, &wifi_3);
  lv_obj_set_style_image_recolor(i_wifi_nen, lv_color_hex(0xB4B4B2), 0);
  lv_obj_set_style_image_recolor_opa(i_wifi_nen, LV_OPA_COVER, 0);
  lv_obj_set_pos(i_wifi_nen, 480 - 16 - 44 - 26, 11);
  i_wifi = lv_image_create(man_chinh);
  lv_image_set_src(i_wifi, &wifi_3);
  lv_obj_set_style_image_recolor(i_wifi, E_MUC, 0);
  lv_obj_set_style_image_recolor_opa(i_wifi, LV_OPA_COVER, 0);
  lv_obj_set_pos(i_wifi, 480 - 16 - 44 - 26, 11);
  cham_mang = khoi(man_chinh, 0, 0, 1, 1, E_NEN, 0);    // giữ cho gd_trang_thai_mang, không hiện
  lv_obj_add_flag(cham_mang, LV_OBJ_FLAG_HIDDEN);

  the_tien = khoi(man_chinh, 16, 38, 208, 266, lv_color_white(), 22);
  bong_nhe(the_tien, 16, 3, 45);
  the_moi = khoi(the_tien, 8, 0, 192, 26, lv_color_hex(0xEEEEEC), 8);   // nền xám nhạt sau dòng mới, mờ dần
  lv_obj_set_style_bg_opa(the_moi, LV_OPA_TRANSP, 0);
  l_tieu_de = nhan(the_tien, &font_vn_14, E_MO, 16, 16, 176);
  lv_label_set_text(l_tieu_de, "Tiền về hôm nay");
  l_tong = nhan(the_tien, &font_tien_28b, E_SO, 15, 40, 180);   // 2.7.0: cách tiêu đề thêm 6 px
  lv_label_set_text(l_tong, "0đ");
  l_luot = nhan(the_tien, &font_vn_11, E_MO, 16, 76, 176);
  for (int i = 0; i < SO_DONG; i++) {
    int y = THE_Y0 + i * THE_DONG;
    the_ke[i] = khoi(the_tien, 16, y - 7, 176, 1, E_KE, 0);
    the_ten[i] = nhan(the_tien, &font_vn_14, E_MUC, 16, y, 84);
    the_so[i] = nhan(the_tien, &font_vn_12b, E_XANH, 100, y + 1, 92);
    lv_obj_set_style_text_align(the_so[i], LV_TEXT_ALIGN_RIGHT, 0);
    // Vùng chạm trong suốt phủ cả dòng; nhấn thì xám nhạt như nút.
    the_cham[i] = khoi(the_tien, 8, y - 6, 192, 26, E_KE, 8);
    lv_obj_set_style_bg_opa(the_cham[i], LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_opa(the_cham[i], LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_add_flag(the_cham[i], LV_OBJ_FLAG_CLICKABLE);
    lv_obj_move_to_index(the_cham[i], 1);              // nằm dưới chữ, trên nền thẻ
    lv_obj_add_event_cb(the_cham[i], mo_gd, LV_EVENT_CLICKED, (void *)(intptr_t)i);
  }

  o_app(0, &app_den_52, "Đèn", mo_den);
  o_app(1, &app_cai_dat_52, "Cài đặt", mo_cd);
  o_app(2, &app_quy_52, "Quỹ", mo_quy);
  o_app(3, &app_lich_52, "Lịch", mo_lich);
  o_app(4, &app_don_hang_52, "Đơn hàng", mo_don);
  o_app(5, &app_hoa_don_52, "Hoá đơn", mo_hoa_don);
  o_app(6, &app_thoi_tiet_52, "Thời tiết", bam_cho);
  o_app(7, &app_chup_man_52, "Chụp màn", mo_chup);
  o_app(8, &app_kho_52, "Kho", mo_kho);
  tao_cham_he_thong();

  l_toast = nhan(man_chinh, &font_vn_12b, lv_color_white(), 0, 0);
  lv_obj_set_style_bg_color(l_toast, E_MUC, 0);
  lv_obj_set_style_bg_opa(l_toast, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(l_toast, 12, 0);
  lv_obj_set_style_pad_hor(l_toast, 14, 0);
  lv_obj_set_style_pad_ver(l_toast, 5, 0);
  lv_obj_align(l_toast, LV_ALIGN_BOTTOM_MID, 0, -10);
  lv_obj_add_flag(l_toast, LV_OBJ_FLAG_HIDDEN);

  // ── Chụp màn (app): QR + mã 4 số — quét bằng iPhone rồi chuyển sang Mac, hoặc gõ tay ──
  bang_chup = khoi(man_chinh, 0, 0, 480, 320, E_NEN, 0);
  lv_obj_add_flag(bang_chup, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *ch_ve = nhan(bang_chup, &font_vn_14, C_XANH, 16, 10);
  lv_label_set_text(ch_ve, "‹ Màn chính");
  lv_obj_add_flag(ch_ve, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(ch_ve, 10);
  lv_obj_add_event_cb(ch_ve, dong_chup, LV_EVENT_CLICKED, nullptr);
  lv_label_set_text(nhan(bang_chup, &font_td_26b, E_SO, 16, 30), "Chụp màn");
  lv_obj_t *ch_nhom = khoi(bang_chup, 16, 72, 448, 232, lv_color_white(), 14);
  lv_obj_t *ch_hd = nhan(ch_nhom, &font_vn_14, E_SO, 16, 16, 250);
  cho_xuong_dong(ch_hd);
  lv_label_set_text(ch_hd, "1. Quét mã bằng điện thoại, hoặc mở deskbot.local trên máy tính cùng Wi-Fi.\n\n"
                           "2. Nhập mã 4 số bên phải.\n\n3. Bấm Chụp: ảnh màn hiện tại tải về máy.");
  qr_chup = lv_qrcode_create(ch_nhom);
  lv_qrcode_set_size(qr_chup, 132);
  lv_qrcode_set_dark_color(qr_chup, E_SO);
  lv_qrcode_set_light_color(qr_chup, lv_color_white());
  lv_obj_set_pos(qr_chup, 296, 16);
  l_qr = nhan(ch_nhom, &font_vn_11, E_MO, 282, 156, 160);
  lv_obj_set_style_text_align(l_qr, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(l_qr, "Mã chụp màn");
  l_ma = nhan(ch_nhom, &font_vn_28, E_SO, 282, 172, 160);
  lv_obj_set_style_text_align(l_ma, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_add_flag(bang_chup, LV_OBJ_FLAG_HIDDEN);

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
  // 7 hàng (3.0.0 thêm Quầy) > 6 hàng vừa màn: nhóm cuộn dọc, hàng cuối lấp ló báo còn nữa.
  lv_obj_t *nhom = khoi(man_cd, 16, 70, 448, 6 * HH, lv_color_white(), 14);
  lv_obj_set_style_clip_corner(nhom, true, 0);
  lv_obj_add_flag(nhom, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(nhom, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(nhom, LV_SCROLLBAR_MODE_OFF);
  hang_cd(nhom, 0, &app_cai_dat_30, "Độ sáng", nullptr, nullptr);
  tr_sang = lv_slider_create(nhom);
  lv_obj_set_size(tr_sang, 150, 6);
  lv_obj_set_pos(tr_sang, 448 - 16 - 150, HH / 2 - 3);
  lv_slider_set_range(tr_sang, 10, 100);
  lv_obj_set_ext_click_area(tr_sang, 16);
  kieu_truot(tr_sang);
  lv_obj_add_event_cb(tr_sang, keo_sang, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_add_event_cb(tr_sang, keo_sang, LV_EVENT_RELEASED, nullptr);
  hang_cd(nhom, 1, &app_am_luong_30, "Âm lượng", nullptr, nullptr);
  tr_am = lv_slider_create(nhom);
  lv_obj_set_size(tr_am, 150, 6);
  lv_obj_set_pos(tr_am, 448 - 16 - 150, HH + HH / 2 - 3);
  lv_slider_set_range(tr_am, 0, 100);
  lv_obj_set_ext_click_area(tr_am, 16);
  kieu_truot(tr_am);
  lv_obj_add_event_cb(tr_am, keo_am, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_add_event_cb(tr_am, keo_am, LV_EVENT_RELEASED, nullptr);
  hang_cd(nhom, 2, &app_don_hang_30, "Quầy", mo_quay, &l_quay_cd);
  lv_label_set_text(l_quay_cd, "Studio  ›");
  hang_cd(nhom, 3, &app_thoi_tiet_30, "Wi-Fi", mo_wifi, &l_wifi_cd);
  lv_obj_t *l_xoay;
  hang_cd(nhom, 4, &app_cai_dat_30, "Xoay màn hình", bam_xoay, &l_xoay);
  lv_label_set_text(l_xoay, "Lật 180°  ›");
  hang_cd(nhom, 5, &app_cai_dat_30, "Cập nhật", bam_cap_nhat, &l_cn_cd);
  lv_label_set_text(l_cn_cd, "Kiểm tra  ›");
  lv_obj_t *l_ht;
  hang_cd(nhom, 6, &app_he_thong_30, "Hệ thống", mo_tt, &l_ht);
  lv_label_set_text(l_ht, "v" PHIEN_BAN "  ›");

  // ── Hệ thống (trong Cài đặt): thông tin máy, phủ lên Cài đặt ──
  bang_tt = khoi(man_cd, 0, 0, 480, 320, E_NEN, 0);
  lv_obj_add_flag(bang_tt, LV_OBJ_FLAG_CLICKABLE);       // nuốt chạm, không lọt xuống màn chính
  lv_obj_t *tt_ve = nhan(bang_tt, &font_vn_14, C_XANH, 16, 10);
  lv_label_set_text(tt_ve, "‹ Cài đặt");
  lv_obj_add_flag(tt_ve, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(tt_ve, 10);
  lv_obj_add_event_cb(tt_ve, dong_tt, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *tt_td = nhan(bang_tt, &font_td_26b, E_SO, 16, 30);
  lv_label_set_text(tt_td, "Hệ thống");
  lv_obj_t *tt_nhom = khoi(bang_tt, 16, 72, 448, 232, lv_color_white(), 14);
  l_tt = nhan(tt_nhom, &font_vn_14, E_SO, 16, 14, 416);
  cho_xuong_dong(l_tt);
  lv_obj_add_flag(bang_tt, LV_OBJ_FLAG_HIDDEN);

  // ── Cài đặt › Wi-Fi: phủ lên Cài đặt như Hệ thống ──
  bang_wifi = khoi(man_cd, 0, 0, 480, 320, E_NEN, 0);
  lv_obj_add_flag(bang_wifi, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *wf_ve = nhan(bang_wifi, &font_vn_14, C_XANH, 16, 10);
  lv_label_set_text(wf_ve, "‹ Cài đặt");
  lv_obj_add_flag(wf_ve, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(wf_ve, 10);
  lv_obj_add_event_cb(wf_ve, dong_wifi, LV_EVENT_CLICKED, nullptr);
  lv_label_set_text(nhan(bang_wifi, &font_td_26b, E_SO, 16, 30), "Wi-Fi");
  wf_nhom = khoi(bang_wifi, 16, 70, 448, 5 * HH, lv_color_white(), 14);
  lv_obj_set_style_clip_corner(wf_nhom, true, 0);
  for (int i = 0; i < 4; i++) {
    lv_obj_t *h = khoi(wf_nhom, 0, i * HH, 448, HH, lv_color_white(), 0);
    lv_obj_add_flag(h, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(h, lv_color_hex(0xEEEEEC), LV_STATE_PRESSED);
    lv_obj_add_event_cb(h, chon_wifi, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    if (i) khoi(h, 16, 0, 432, 1, E_KE, 0);
    wf_hang[i] = h;
    wf_ten[i] = nhan(h, &font_vn_16, E_SO, 16, (HH - 20) / 2, 250);
    wf_phai[i] = nhan(h, &font_vn_14, E_MO, 270, (HH - 18) / 2 + 1, 162);
    lv_obj_set_style_text_align(wf_phai[i], LV_TEXT_ALIGN_RIGHT, 0);
    wf_xoa[i] = nhan(h, &font_vn_14, C_DO, 270, (HH - 18) / 2 + 1);
    lv_label_set_text(wf_xoa[i], "Xoá");
    lv_obj_add_flag(wf_xoa[i], LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(wf_xoa[i], 10);
    lv_obj_add_event_cb(wf_xoa[i], xoa_wifi, LV_EVENT_CLICKED, (void *)(intptr_t)i);
  }
  wf_them = khoi(wf_nhom, 0, 0, 448, HH, lv_color_white(), 0);
  lv_obj_add_flag(wf_them, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_color(wf_them, lv_color_hex(0xEEEEEC), LV_STATE_PRESSED);
  lv_obj_add_event_cb(wf_them, them_wifi, LV_EVENT_CLICKED, nullptr);
  khoi(wf_them, 16, 0, 432, 1, E_KE, 0);
  lv_label_set_text(nhan(wf_them, &font_vn_16, C_XANH, 16, (HH - 20) / 2), "Dò và thêm Wi-Fi khác…");
  lv_obj_t *wf_goi_y = nhan(bang_wifi, &font_vn_11, E_MO, 16, 0, 448);
  cho_xuong_dong(wf_goi_y);
  lv_obj_set_y(wf_goi_y, 0);
  lv_obj_set_user_data(bang_wifi, wf_goi_y);
  lv_label_set_text(wf_goi_y, "Chạm mạng khác để chuyển (deskbot khởi động lại). Lúc mở máy bo tự dò và vào "
                              "mạng đã lưu có sóng mạnh nhất, mang bo về nhà là tự vào Wi-Fi nhà.");
  lv_obj_add_flag(bang_wifi, LV_OBJ_FLAG_HIDDEN);

  // ── Cài đặt › Quầy: phủ lên Cài đặt như Wi-Fi. Danh sách do sidebot gửi (Studio + hội chợ mở hôm nay) ──
  bang_quay = khoi(man_cd, 0, 0, 480, 320, E_NEN, 0);
  lv_obj_add_flag(bang_quay, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *q_ve = nhan(bang_quay, &font_vn_14, C_XANH, 16, 10);
  lv_label_set_text(q_ve, "‹ Cài đặt");
  lv_obj_add_flag(q_ve, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(q_ve, 10);
  lv_obj_add_event_cb(q_ve, dong_quay, LV_EVENT_CLICKED, nullptr);
  lv_label_set_text(nhan(bang_quay, &font_td_26b, E_SO, 16, 30), "Quầy");
  q_nhom = khoi(bang_quay, 16, 70, 448, HH, lv_color_white(), 14);
  lv_obj_set_style_clip_corner(q_nhom, true, 0);
  for (int i = 0; i < 6; i++) {
    lv_obj_t *h = khoi(q_nhom, 0, i * HH, 448, HH, lv_color_white(), 0);
    lv_obj_add_flag(h, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(h, lv_color_hex(0xEEEEEC), LV_STATE_PRESSED);
    lv_obj_add_event_cb(h, chon_quay, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    if (i) khoi(h, 16, 0, 432, 1, E_KE, 0);
    q_hang[i] = h;
    q_ten[i] = nhan(h, &font_vn_16, E_SO, 16, (HH - 20) / 2, 300);
    q_phai[i] = nhan(h, &font_vn_14, E_MO, 320, (HH - 18) / 2 + 1, 112);
    lv_obj_set_style_text_align(q_phai[i], LV_TEXT_ALIGN_RIGHT, 0);
    if (i) lv_obj_add_flag(h, LV_OBJ_FLAG_HIDDEN);
  }
  lv_label_set_text(q_ten[0], "Studio");
  lv_label_set_text(q_phai[0], "Đang dùng");
  lv_obj_set_style_text_color(q_phai[0], E_XANH, 0);
  q_goi_y = nhan(bang_quay, &font_vn_11, E_MO, 16, 70 + HH + 10, 448);
  cho_xuong_dong(q_goi_y);
  lv_label_set_text(q_goi_y, "deskbot tự hiện QR thanh toán phía khách khi có đơn lập ở quầy này (trang quầy "
                             "hoặc /order trên Discord). Hội chợ chỉ hiện trong những ngày đang diễn ra, hết "
                             "ngày thì bo tự về Studio.");
  lv_obj_add_flag(bang_quay, LV_OBJ_FLAG_HIDDEN);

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
  l_cai_noi_dung = nhan(man_cai, &font_vn_14, C_CHU, 20, 56, 256);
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
  nut(man_cai, "Huỷ, giữ Wi-Fi cũ", 20, 266, 200, false, bam_huy_cai);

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
  else if (g.so_tien < 0) s += " · tiền ra";
  return s;
}

static int64_t tong_cu = -1, dem_tu, dem_den;
static void dem_tong(void *o, int32_t v) {
  lv_label_set_text((lv_obj_t *)o, tien(dem_tu + (dem_den - dem_tu) * v / 1000).c_str());
}

void gd_cap_nhat(const TrangThai &tt, int moi_idx) {
  lv_obj_t *dang = lv_screen_active();
  if (dang != man_chinh && dang != man_cd && !mc_dang_mo() && !ma_dang_mo() && !md_dang_mo() && !cw_dang_mo() && !mq_dang_mo())
    lv_screen_load(man_chinh);   // 2.8.0: thêm app Đèn + màn chọn Wi-Fi (trước đó Đèn bị kéo về sau ~4 giây)   // màn chờ/Cài đặt/app: ở yên
  lv_label_set_text(l_gio, tt.bay_gio.c_str());
  dat_cham_he_thong(tt.ht_mau, tt.ht_chu);
  lv_label_set_text(l_tong, tien(tt.tong_hom_nay).c_str());
  String sl = String(tt.so_luot) + " lượt";
  if (tt.tong_co_the_thieu) sl += " · tổng có thể thiếu";
  else if (tt.tong_ra > 0) sl += " · đã chi " + tien(tt.tong_ra);   // 2.3.0: tổng tiền ra hôm nay
  else if (tt.n && tt.gd[0].gio.length()) sl += " · mới nhất " + tt.gd[0].gio;
  lv_label_set_text(l_luot, sl.c_str());
  lv_obj_set_style_text_color(l_luot, tt.tong_co_the_thieu ? C_CAM : E_MO, 0);
  for (int i = 0; i < SO_DONG; i++) {
    bool co = i < tt.n;
    if (i == 0 || co) lv_obj_remove_flag(the_ke[i], LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(the_ke[i], LV_OBJ_FLAG_HIDDEN);
    the_id[i] = co ? tt.gd[i].id : String("");
    the_ra[i] = co && tt.gd[i].so_tien < 0;
    if (!co) {
      lv_obj_set_width(the_ten[i], i == 0 ? 176 : 84);
      lv_label_set_text(the_ten[i], i == 0 ? "Chưa có khoản nào" : "");
      lv_obj_set_style_text_color(the_ten[i], i == 0 ? E_MO : E_MUC, 0);
      lv_label_set_text(the_so[i], "");
      continue;
    }
    const GiaoDich &g = tt.gd[i];
    String ten = g.nguoi_gui.length() ? g.nguoi_gui : g.noi_dung;
    if (!ten.length()) ten = "Chuyển khoản";
    lv_obj_set_width(the_ten[i], 84);
    lv_label_set_text(the_ten[i], ten.c_str());
    lv_obj_set_style_text_color(the_ten[i], E_MUC, 0);
    lv_label_set_text(the_so[i], tien(g.so_tien, true).c_str());
    // nội bộ: xám, không cộng; tiền ra: đỏ gạch "−…" (2.3.0)
    lv_obj_set_style_text_color(the_so[i], g.noi_bo ? E_MO : g.so_tien < 0 ? E_RA : E_XANH, 0);
  }
  if (moi_idx >= 0 && moi_idx < SO_DONG) {
    // Khoản mới: nền xám nhạt sau dòng đó rồi mờ dần, tổng đếm lên — không đổi màu cả thẻ.
    lv_obj_set_y(the_moi, THE_Y0 + moi_idx * THE_DONG - 6);
    lv_obj_set_style_bg_opa(the_moi, LV_OPA_COVER, 0);
    het_nhay = millis() + 6000;
    if (tong_cu >= 0 && tong_cu < tt.tong_hom_nay) {
      lv_anim_t a; lv_anim_init(&a);
      lv_anim_set_var(&a, l_tong);
      lv_anim_set_values(&a, 0, 1000);
      lv_anim_set_duration(&a, 900);
      lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
      dem_tu = tong_cu; dem_den = tt.tong_hom_nay;
      lv_anim_set_exec_cb(&a, dem_tong);
      lv_anim_start(&a);
    }
  }
  tong_cu = tt.tong_hom_nay;
}

void gd_tick() {
  if (het_nhay) {
    int32_t con = (int32_t)(het_nhay - millis());     // 2 giây cuối: mờ dần
    if (con <= 0) { lv_obj_set_style_bg_opa(the_moi, LV_OPA_TRANSP, 0); het_nhay = 0; }
    else if (con < 2000) lv_obj_set_style_bg_opa(the_moi, (lv_opa_t)(255 * con / 2000), 0);
  }
  if (het_toast && (int32_t)(millis() - het_toast) > 0) {
    lv_obj_add_flag(l_toast, LV_OBJ_FLAG_HIDDEN);
    het_toast = 0;
  }
}

void gd_dat_thong_tin(const ThongTin &t) {
  lv_label_set_text_fmt(l_tt,
      "Phiên bản %s%s\n%s\n\nWi-Fi %s (%d dBm) · IP %s\nTên trên mạng: %s\nÂm thanh %s · Cảm ứng %s",
      PHIEN_BAN, gio_ra_ban(), t.cap_nhat.c_str(), t.wifi.c_str(), t.rssi, t.ip.c_str(), t.chup_ngan.c_str(), t.codec.c_str(), t.cam_ung.c_str());
  // Dòng "Cập nhật" có thể dài (lỗi TLS, ghi chú crash): chữ nhỏ lại cho khỏi tràn xuống nút.
  lv_label_set_text_fmt(l_wifi_cd, "%s  ›", t.wifi.c_str());
  lv_label_set_text_fmt(l_cn_cd, "%s  ›", t.cap_nhat.c_str());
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

void gd_dat_ds_wifi(const String *ten, int n) {
  for (int i = 0; i < 4; i++) {
    if (i >= n) { lv_obj_add_flag(wf_hang[i], LV_OBJ_FLAG_HIDDEN); continue; }
    lv_obj_remove_flag(wf_hang[i], LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(wf_ten[i], ten[i].c_str());
    lv_label_set_text(wf_phai[i], i == 0 ? "Đang dùng" : "Chuyển  ›");
    lv_obj_set_style_text_color(wf_phai[i], i == 0 ? E_XANH : E_MO, 0);
    // "Xoá" đứng trái chữ "Chuyển", chỉ với mạng không dùng.
    if (i == 0) lv_obj_add_flag(wf_xoa[i], LV_OBJ_FLAG_HIDDEN);
    else { lv_obj_remove_flag(wf_xoa[i], LV_OBJ_FLAG_HIDDEN); lv_obj_set_x(wf_xoa[i], 290); }
  }
  lv_obj_set_y(wf_them, (n < 0 ? 0 : n) * HH);
  if (n >= 4) lv_obj_add_flag(wf_them, LV_OBJ_FLAG_HIDDEN); else lv_obj_remove_flag(wf_them, LV_OBJ_FLAG_HIDDEN);
  int cao = (n >= 4 ? 4 : n + 1) * HH;
  lv_obj_set_height(wf_nhom, cao);
  lv_obj_set_y((lv_obj_t *)lv_obj_get_user_data(bang_wifi), 70 + cao + 10);
}

void gd_dat_quay(const TrangThai &tt) {
  if (!tt.co_quay) return;
  char b[64];
  snprintf(b, sizeof b, "%s  ›", tt.quay_ten);
  lv_label_set_text(l_quay_cd, b);
  int n = tt.n_quay < 1 ? 1 : tt.n_quay;
  for (int i = 0; i < 6; i++) {
    if (i >= tt.n_quay) { if (i) lv_obj_add_flag(q_hang[i], LV_OBJ_FLAG_HIDDEN); continue; }
    lv_obj_remove_flag(q_hang[i], LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(q_ten[i], tt.quay_ds[i].ten);
    bool dang = !strcmp(tt.quay_ds[i].id, tt.quay_id);
    lv_label_set_text(q_phai[i], dang ? "Đang dùng" : "Chọn  ›");
    lv_obj_set_style_text_color(q_phai[i], dang ? E_XANH : E_MO, 0);
  }
  lv_obj_set_height(q_nhom, n * HH);
  lv_obj_set_y(q_goi_y, 70 + n * HH + 10);
}

SuKien gd_su_kien() { SuKien s = su_kien; su_kien = SK_KHONG; return s; }

void gd_dat_im_lang(bool) {}

void gd_dat_ham_am_luong(void (*ham)(int phan_tram, bool luu), int hien_tai) {
  ham_am_luong = ham;
  lv_slider_set_value(tr_am, hien_tai, LV_ANIM_OFF);
}

// rssi: -1 = chưa có Wi-Fi (chỉ nền xám); còn lại 3/2/1 vạch theo dBm.
void gd_dat_wifi(int rssi, bool ket_noi) {
  if (!ket_noi) { lv_obj_add_flag(i_wifi, LV_OBJ_FLAG_HIDDEN); return; }
  lv_obj_remove_flag(i_wifi, LV_OBJ_FLAG_HIDDEN);
  lv_image_set_src(i_wifi, rssi >= -60 ? &wifi_3 : rssi >= -72 ? &wifi_2 : &wifi_1);
}
