// Màn app Quỹ / Đơn hàng / Hoá đơn (2.1.0) — xem man_app.h.
#include "man_app.h"
#include "giao_dien.h"
#include <lvgl.h>
#include "esp_heap_caps.h"

LV_FONT_DECLARE(font_vn_11);
LV_FONT_DECLARE(font_vn_12b);
LV_FONT_DECLARE(font_vn_14);
LV_FONT_DECLARE(font_vn_16b);
LV_FONT_DECLARE(font_vn_20);
LV_FONT_DECLARE(font_td_26b);
LV_FONT_DECLARE(font_tien_28b);

// Cùng bảng màu ESSENSE Gray với giao_dien.cpp.
#define E_NEN   lv_color_hex(0xDDDDDD)
#define E_MUC   lv_color_hex(0x42423F)
#define E_SO    lv_color_hex(0x222221)
#define E_MO    lv_color_hex(0x7C7C78)
#define E_KE    lv_color_hex(0xEEEEEC)
#define E_XANH  lv_color_hex(0x3A7553)
#define E_CAM   lv_color_hex(0x9A5209)
#define E_DO    lv_color_hex(0xC4372C)
#define E_LINK  lv_color_hex(0x1F74C9)

static const uint32_t HOI_LAI_MS = 10000;        // app đang mở: hỏi lại mỗi 10 giây (server giữ số 10–60 s)
static const uint32_t DANG_TINH_MS = 4000;       // server chưa có số: hỏi lại sớm
static const uint32_t LOI_MS = 10000;
static const uint32_t TU_DONG_MS = 2UL * 60 * 1000;   // không chạm 2 phút: về màn chính, quên mã

static lv_obj_t *man_ds, *man_khoa, *man_ct;
#define E_RA    lv_color_hex(0xB5483B)   // tiền ra, cùng màu thẻ tiền về
static lv_obj_t *l_td, *l_cap_nhat, *the_o, *ds, *l_trong;
static lv_obj_t *o_nhan[APP_O], *o_gia_tri[APP_O], *o_ke[APP_O];
static lv_obj_t *r_hang[APP_DONG], *r_chinh[APP_DONG], *r_phu[APP_DONG], *r_so[APP_DONG], *r_tag[APP_DONG], *r_ke[APP_DONG];
static lv_obj_t *cham[4], *l_khoa_tt, *l_khoa_td;

static char ten_app[40], tieu_de[32];
static char pin_nho[5];             // mã đúng gần nhất, quên sau NHO_PIN_MS
static uint32_t pin_luc;
static const uint32_t NHO_PIN_MS = 2UL * 60 * 1000;
static bool can_pin, mo_khoa, dang_mo, cho_kq;
static char pin[5];
static int n_pin;
static uint32_t lan_hoi, hoi_sau;
static char cap_nhat_cuoi[8];
static bool co_so;
static KetQuaApp *kq;    // PSRAM

static lv_color_t mau(const char *m) {
  if (!strcmp(m, "ok")) return E_XANH;
  if (!strcmp(m, "cho")) return E_CAM;
  if (!strcmp(m, "loi")) return E_DO;
  if (!strcmp(m, "mo")) return E_MO;
  return E_SO;
}

static lv_obj_t *khoi(lv_obj_t *cha, int x, int y, int w, int h, lv_color_t nen, int bo) {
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

static lv_obj_t *nhan(lv_obj_t *cha, const lv_font_t *f, lv_color_t m, int x, int y, int w = 0) {
  lv_obj_t *l = lv_label_create(cha);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, m, 0);
  lv_obj_set_pos(l, x, y);
  if (w) {
    lv_obj_set_size(l, w, lv_font_get_line_height(f));
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
  }
  lv_label_set_text(l, "");
  return l;
}

static void bam_ve(lv_event_t *) { ma_dong(); }
static bool la_ct();
static void ve_ct(const KetQuaApp &k);

static lv_obj_t *man_co_dau(lv_obj_t **td) {
  lv_obj_t *m = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(m, E_NEN, 0);
  lv_obj_set_style_pad_all(m, 0, 0);
  lv_obj_remove_flag(m, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *ve = nhan(m, &font_vn_14, E_LINK, 16, 10);
  lv_label_set_text(ve, "‹ Màn chính");
  lv_obj_add_flag(ve, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(ve, 12);
  lv_obj_add_event_cb(ve, bam_ve, LV_EVENT_CLICKED, nullptr);
  *td = nhan(m, &font_td_26b, E_SO, 16, 30, 300);
  return m;
}

// ── Bàn phím mã ──────────────────────────────────────────────────────────────
static void ve_cham() {
  for (int i = 0; i < 4; i++) {
    lv_obj_set_style_bg_opa(cham[i], i < n_pin ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
  }
}

static void gui_pin() {
  pin[n_pin] = 0;
  cho_kq = true;
  lan_hoi = millis();
  app_hoi(ten_app, pin);
  ma_ve_khoa("Đang kiểm mã...", 0, 4);   // font 12b không có "…"
}

static void bam_phim(lv_event_t *e) {
  if (cho_kq && !mo_khoa) return;               // đang kiểm mã: bỏ phím
  intptr_t k = (intptr_t)lv_event_get_user_data(e);
  if (k == -1) { if (n_pin) n_pin--; }
  else if (n_pin < 4) pin[n_pin++] = '0' + k;
  ve_cham();
  if (n_pin == 1) lv_label_set_text(l_khoa_tt, "");
  if (n_pin == 4) gui_pin();
}

static void tao_khoa() {
  man_khoa = man_co_dau(&l_khoa_td);
  lv_obj_t *the = khoi(man_khoa, 16, 70, 208, 234, lv_color_white(), 14);
  lv_obj_t *t = nhan(the, &font_vn_16b, E_SO, 16, 16, 176);
  lv_label_set_text(t, "Nhập mã");
  lv_obj_t *g = nhan(the, &font_vn_14, E_MO, 16, 42, 176);
  lv_obj_set_height(g, LV_SIZE_CONTENT);
  lv_label_set_long_mode(g, LV_LABEL_LONG_WRAP);
  lv_label_set_text(g, "Mã 4 số để xem quỹ và chi tiết khoản tiền. Nhập một lần dùng được 2 phút.");
  for (int i = 0; i < 4; i++) {
    cham[i] = khoi(the, 55 + i * 28, 124, 14, 14, E_SO, 7);
    lv_obj_set_style_border_color(cham[i], E_MO, 0);
    lv_obj_set_style_border_width(cham[i], 2, 0);
  }
  l_khoa_tt = nhan(the, &font_vn_12b, E_MO, 16, 160, 176);
  lv_obj_set_height(l_khoa_tt, LV_SIZE_CONTENT);
  lv_label_set_long_mode(l_khoa_tt, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(l_khoa_tt, LV_TEXT_ALIGN_CENTER, 0);

  static const char *CHU[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "", "0", "Xoá"};
  static const int GIA_TRI[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, -2, 0, -1};
  for (int i = 0; i < 12; i++) {
    if (GIA_TRI[i] == -2) continue;
    int c = i % 3, r = i / 3;
    lv_obj_t *p = khoi(man_khoa, 240 + c * 78, 70 + r * 61, 68, 50, lv_color_white(), 12);
    lv_obj_add_flag(p, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(p, E_KE, LV_STATE_PRESSED);
    lv_obj_set_style_shadow_color(p, E_MUC, 0);
    lv_obj_set_style_shadow_width(p, 6, 0);
    lv_obj_set_style_shadow_offset_y(p, 1, 0);
    lv_obj_set_style_shadow_opa(p, 30, 0);
    lv_obj_add_event_cb(p, bam_phim, LV_EVENT_CLICKED, (void *)(intptr_t)GIA_TRI[i]);
    lv_obj_t *l = lv_label_create(p);
    lv_obj_set_style_text_font(l, GIA_TRI[i] == -1 ? &font_vn_14 : &font_vn_20, 0);
    lv_obj_set_style_text_color(l, E_SO, 0);
    lv_label_set_text(l, CHU[i]);
    lv_obj_center(l);
  }
}

void ma_ve_khoa(const char *trang_thai, int m, int so_cham) {
  n_pin = so_cham;
  ve_cham();
  lv_label_set_text(l_khoa_tt, trang_thai);
  lv_obj_set_style_text_color(l_khoa_tt, m == 1 ? E_DO : m == 2 ? E_CAM : E_MO, 0);
}

// ── Màn danh sách ────────────────────────────────────────────────────────────
static const int HANG = 40;

static void tao_ds() {
  man_ds = man_co_dau(&l_td);
  l_cap_nhat = nhan(man_ds, &font_vn_11, E_MO, 264, 44, 200);
  lv_obj_set_style_text_align(l_cap_nhat, LV_TEXT_ALIGN_RIGHT, 0);

  the_o = khoi(man_ds, 16, 70, 448, 60, lv_color_white(), 14);
  for (int i = 0; i < APP_O; i++) {
    o_ke[i] = khoi(the_o, 0, 12, 1, 36, E_KE, 0);
    o_nhan[i] = nhan(the_o, &font_vn_11, E_MO, 0, 11, 100);
    o_gia_tri[i] = nhan(the_o, &font_vn_16b, E_SO, 0, 28, 100);
  }

  ds = khoi(man_ds, 16, 142, 448, 162, lv_color_white(), 14);
  lv_obj_set_style_clip_corner(ds, true, 0);
  lv_obj_add_flag(ds, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(ds, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_scroll_dir(ds, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(ds, LV_SCROLLBAR_MODE_ACTIVE);
  lv_obj_set_style_pad_bottom(ds, 4, 0);
  for (int i = 0; i < APP_DONG; i++) {
    lv_obj_t *h = khoi(ds, 0, i * HANG, 448, HANG, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(h, LV_OPA_TRANSP, 0);
    r_hang[i] = h;
    r_ke[i] = khoi(h, 16, 0, 416, 1, E_KE, 0);
    r_chinh[i] = nhan(h, &font_vn_14, E_SO, 16, 4, 270);
    r_phu[i] = nhan(h, &font_vn_11, E_MO, 16, 23, 270);
    r_so[i] = nhan(h, &font_vn_12b, E_SO, 296, 5, 136);
    lv_obj_set_style_text_align(r_so[i], LV_TEXT_ALIGN_RIGHT, 0);
    r_tag[i] = nhan(h, &font_vn_11, E_MO, 296, 23, 136);
    lv_obj_set_style_text_align(r_tag[i], LV_TEXT_ALIGN_RIGHT, 0);
  }
  l_trong = nhan(ds, &font_vn_14, E_MO, 16, 16, 416);
  lv_obj_set_height(l_trong, LV_SIZE_CONTENT);
  lv_label_set_long_mode(l_trong, LV_LABEL_LONG_WRAP);
}

void ma_ve(const KetQuaApp &k) {
  if (!strcmp(k.kieu, "chi_tiet") || (la_ct() && dang_mo)) {
    ve_ct(k);
    if (dang_mo && mo_khoa && lv_screen_active() == man_ds) lv_screen_load(man_ct);
    return;
  }
  lv_label_set_text(l_td, k.tieu_de[0] ? k.tieu_de : tieu_de);
  // Ô số liệu: chia đều bề ngang; không có ô nào thì danh sách lên chiếm chỗ.
  int n = k.n_o;
  if (n) {
    lv_obj_remove_flag(the_o, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_pos(ds, 16, 142);
    lv_obj_set_height(ds, 162);
  } else {
    lv_obj_add_flag(the_o, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_pos(ds, 16, 70);
    lv_obj_set_height(ds, 234);
  }
  int w = n ? 448 / n : 448;
  for (int i = 0; i < APP_O; i++) {
    bool co = i < n;
    lv_obj_t *ob[3] = {o_nhan[i], o_gia_tri[i], o_ke[i]};
    for (lv_obj_t *o : ob) { if (co) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN); }
    if (!co) continue;
    if (i == 0) lv_obj_add_flag(o_ke[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_x(o_ke[i], i * w);
    lv_obj_set_pos(o_nhan[i], i * w + 16, 11);
    lv_obj_set_width(o_nhan[i], w - 24);
    lv_obj_set_pos(o_gia_tri[i], i * w + 16, 28);
    lv_obj_set_width(o_gia_tri[i], w - 24);
    lv_label_set_text(o_nhan[i], k.o[i].nhan);
    lv_label_set_text(o_gia_tri[i], k.o[i].gia_tri);
    lv_obj_set_style_text_color(o_gia_tri[i], mau(k.o[i].mau), 0);
  }
  for (int i = 0; i < APP_DONG; i++) {
    if (i >= k.n_dong) { lv_obj_add_flag(r_hang[i], LV_OBJ_FLAG_HIDDEN); continue; }
    const AppDong &d = k.dong[i];
    lv_obj_remove_flag(r_hang[i], LV_OBJ_FLAG_HIDDEN);
    if (i) lv_obj_remove_flag(r_ke[i], LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(r_ke[i], LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(r_chinh[i], d.chinh);
    // Dòng tiêu đề mục (vd "Giao dịch gần đây" trong Quỹ): chữ nhỏ xám sát đáy hàng.
    lv_obj_set_style_text_font(r_chinh[i], d.muc ? &font_vn_12b : &font_vn_14, 0);
    lv_obj_set_style_text_color(r_chinh[i], d.muc ? E_MO : E_SO, 0);
    lv_label_set_text(r_phu[i], d.phu);
    lv_label_set_text(r_so[i], d.so);
    // Không có nhãn trạng thái thì màu nằm ở con số: đỏ = âm/lỗi, xanh = hàng/tiền vào (Kho).
    lv_obj_set_style_text_color(r_so[i], d.tag[0] ? E_SO : !strcmp(d.mau, "loi") ? E_DO
                                       : !strcmp(d.mau, "ok") ? E_XANH : E_SO, 0);
    lv_label_set_text(r_tag[i], d.tag);
    lv_obj_set_style_text_color(r_tag[i], mau(d.mau), 0);
    // Không có phụ đề thì dòng chính xuống giữa hàng.
    lv_obj_set_y(r_chinh[i], d.muc ? 20 : d.phu[0] ? 4 : 11);
    lv_obj_set_y(r_so[i], d.tag[0] ? 5 : 12);
  }
  if (k.n_dong) lv_obj_add_flag(l_trong, LV_OBJ_FLAG_HIDDEN);
  else {
    lv_obj_remove_flag(l_trong, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(l_trong, k.trong[0] ? k.trong : "Chưa có gì");
  }
  if (k.loi[0]) {
    lv_label_set_text(l_cap_nhat, k.loi);
    lv_obj_set_style_text_color(l_cap_nhat, E_CAM, 0);
  } else {
    lv_label_set_text_fmt(l_cap_nhat, k.cap_nhat[0] ? "Cập nhật %s" : "%s", k.cap_nhat);
    lv_obj_set_style_text_color(l_cap_nhat, E_MO, 0);
  }
}

// Lượt hỏi lại hỏng khi đã có số: giữ số cũ, chỉ báo ở góc phải.
static void bao_loi_goc(const char *chu) {
  char b[96];
  if (cap_nhat_cuoi[0]) snprintf(b, sizeof b, "%s · số lúc %s", chu, cap_nhat_cuoi);
  else snprintf(b, sizeof b, "%s", chu);
  lv_label_set_text(l_cap_nhat, b);
  lv_obj_set_style_text_color(l_cap_nhat, E_CAM, 0);
}

// ── Màn chi tiết một khoản (2.7.0, phương án A một nền, chốt 02/12/2026) ────
// Một thẻ trắng 448×266, vạch dọc chia cột trái 2/3 (số tiền, giờ, người, nội dung CK đầy đủ,
// dòng sổ ghim đáy) và cột phải 1/3 (Quỹ rồi các mục phụ: Mục, Nhân sự, Đối tác, hoá đơn khi có…).
static const int CT_TRAI = 4, CT_PHAI = 7, CT_W = 262, CT_X = 310, CT_WR = 122;
static lv_obj_t *ct_loai, *ct_so, *ct_luc, *ct_ke_day, *ct_day_n, *ct_day_g, *ct_trong;
static lv_obj_t *ct_tn[CT_TRAI], *ct_tg[CT_TRAI], *ct_pn[CT_PHAI], *ct_pg[CT_PHAI];

static void tao_ct() {
  man_ct = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(man_ct, E_NEN, 0);
  lv_obj_set_style_pad_all(man_ct, 0, 0);
  lv_obj_remove_flag(man_ct, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *ve = nhan(man_ct, &font_vn_14, E_LINK, 16, 10);
  lv_label_set_text(ve, "‹ Màn chính");
  lv_obj_add_flag(ve, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(ve, 12);
  lv_obj_add_event_cb(ve, bam_ve, LV_EVENT_CLICKED, nullptr);
  ct_loai = nhan(man_ct, &font_vn_12b, E_MO, 200, 12, 264);
  lv_obj_set_style_text_align(ct_loai, LV_TEXT_ALIGN_RIGHT, 0);

  lv_obj_t *t = khoi(man_ct, 16, 38, 448, 266, lv_color_white(), 14);
  lv_obj_set_style_shadow_color(t, E_MUC, 0);
  lv_obj_set_style_shadow_width(t, 12, 0);
  lv_obj_set_style_shadow_offset_y(t, 2, 0);
  lv_obj_set_style_shadow_opa(t, 30, 0);
  ct_so = nhan(t, &font_tien_28b, E_SO, 16, 14, CT_W);
  ct_luc = nhan(t, &font_vn_11, E_MO, 16, 50, CT_W);
  khoi(t, 16, 72, CT_W, 1, E_KE, 0);
  for (int i = 0; i < CT_TRAI; i++) {
    ct_tn[i] = nhan(t, &font_vn_11, E_MO, 16, 0, CT_W);
    ct_tg[i] = nhan(t, &font_vn_14, E_MUC, 16, 0, CT_W);
  }
  ct_ke_day = khoi(t, 16, 206, CT_W, 1, E_KE, 0);
  ct_day_n = nhan(t, &font_vn_11, E_MO, 16, 216, CT_W);
  ct_day_g = nhan(t, &font_vn_14, E_SO, 16, 231, CT_W);
  ct_trong = nhan(t, &font_vn_14, E_MO, 16, 86, CT_W);
  lv_obj_set_height(ct_trong, LV_SIZE_CONTENT);
  lv_label_set_long_mode(ct_trong, LV_LABEL_LONG_WRAP);
  khoi(t, 294, 16, 1, 234, E_KE, 0);                         // vạch dọc
  for (int i = 0; i < CT_PHAI; i++) {
    ct_pn[i] = nhan(t, &font_vn_11, E_MO, CT_X, 14 + i * 35, CT_WR);
    ct_pg[i] = nhan(t, &font_vn_14, E_SO, CT_X, 28 + i * 35, CT_WR);
  }
}

static void an(lv_obj_t *o, bool an_) { if (an_) lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN); else lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN); }

static void ve_ct(const KetQuaApp &k) {
  const char *td = k.tieu_de[0] ? k.tieu_de : tieu_de;
  if (k.loi[0]) {                                             // Notion lỗi: báo ở góc phải đầu màn
    lv_label_set_text(ct_loai, k.loi);
    lv_obj_set_style_text_color(ct_loai, E_CAM, 0);
  } else {
    lv_label_set_text(ct_loai, !strcmp(td, "Khoản chi") ? "KHOẢN CHI" : !strcmp(td, "Tiền về") ? "TIỀN VỀ" : td);
    lv_obj_set_style_text_color(ct_loai, E_MO, 0);
  }
  bool co = k.n_o > 0;
  // Tiền về: thêm "+" như trên thẻ (sidebot chỉ gửi dấu trừ cho khoản chi).
  char so[40];
  bool vao = co && strcmp(k.o[0].mau, "loi") && k.o[0].gia_tri[0] >= '0' && k.o[0].gia_tri[0] <= '9';
  snprintf(so, sizeof so, "%s%s", vao ? "+" : "", co ? k.o[0].gia_tri : "");
  lv_label_set_text(ct_so, so);
  lv_obj_set_style_text_color(ct_so, co && !strcmp(k.o[0].mau, "loi") ? E_RA : E_XANH, 0);
  lv_label_set_text(ct_luc, k.n_o > 2 ? k.o[2].gia_tri : "");

  int nt = 0, np = 0, y = 82;
  bool co_day = false;
  for (int i = 0; i < k.n_dong; i++) {
    const AppDong &d = k.dong[i];
    if (d.phai) {
      if (np >= CT_PHAI) continue;
      lv_label_set_text(ct_pn[np], d.phu);
      lv_label_set_text(ct_pg[np], d.chinh);
      np++;
    } else if (d.day) {
      co_day = true;
      lv_label_set_text(ct_day_n, d.phu);
      lv_label_set_text(ct_day_g, d.chinh);
      lv_obj_set_style_text_color(ct_day_g, !strcmp(d.mau, "cho") ? E_CAM : E_SO, 0);
    } else if (nt < CT_TRAI && y < 186) {
      lv_obj_t *n = ct_tn[nt], *g = ct_tg[nt];
      lv_obj_set_y(n, y);
      lv_label_set_text(n, d.phu);
      const lv_font_t *f = d.dam ? &font_vn_16b : &font_vn_14;
      int lh = lv_font_get_line_height(f);
      int dong = d.dai ? max(1, min(3, (204 - y - 15) / lh)) : 1;   // nội dung CK: tối đa 3 dòng, trên vạch dòng sổ
      lv_obj_set_style_text_font(g, f, 0);
      lv_obj_set_style_text_color(g, d.dam ? E_SO : E_MUC, 0);
      lv_obj_set_y(g, y + 15);
      lv_obj_set_height(g, lh * dong + 2);   // +2: LONG_DOT cắt hụt một dòng nếu vừa khít
      lv_label_set_long_mode(g, LV_LABEL_LONG_DOT);
      lv_label_set_text(g, d.chinh);
      y += 15 + lh * dong + 8;
      nt++;
    }
  }
  for (int i = 0; i < CT_TRAI; i++) { an(ct_tn[i], i >= nt); an(ct_tg[i], i >= nt); }
  for (int i = 0; i < CT_PHAI; i++) { an(ct_pn[i], i >= np); an(ct_pg[i], i >= np); }
  an(ct_ke_day, !co_day); an(ct_day_n, !co_day); an(ct_day_g, !co_day);
  an(ct_trong, k.n_dong > 0);
  lv_label_set_text(ct_trong, k.trong[0] ? k.trong : "");
}

static bool la_ct() { return !strncmp(ten_app, "gd-", 3); }
static lv_obj_t *man_noi_dung() { return la_ct() ? man_ct : man_ds; }

static void ve_trong(const char *chu) {
  memset(kq, 0, sizeof(KetQuaApp));
  snprintf(kq->trong, sizeof kq->trong, "%s", chu);
  ma_ve(*kq);
}

void ma_tao() {
  kq = (KetQuaApp *)heap_caps_calloc(1, sizeof(KetQuaApp), MALLOC_CAP_SPIRAM);
}

// Dựng màn lần đầu mở app (không dựng sẵn lúc khởi động): bo chưa ai mở app thì không tốn gì.
static void tao_neu_chua() {
  if (man_ds) return;
  tao_ds();
  tao_khoa();
  tao_ct();
}

void ma_mo(const char *ten, const char *td, bool pin_) {
  tao_neu_chua();
  snprintf(ten_app, sizeof ten_app, "%s", ten);
  snprintf(tieu_de, sizeof tieu_de, "%s", td);
  can_pin = pin_;
  mo_khoa = !pin_;
  dang_mo = true;
  co_so = false;
  cap_nhat_cuoi[0] = 0;
  n_pin = 0;
  memset(pin, 0, sizeof pin);
  lv_obj_scroll_to_y(ds, 0, LV_ANIM_OFF);
  bool nho = can_pin && pin_nho[0] && millis() - pin_luc < NHO_PIN_MS;
  if (can_pin && !nho) pin_nho[0] = 0;
  if (nho) { memcpy(pin, pin_nho, sizeof pin); n_pin = 4; mo_khoa = true; }
  if (can_pin && !nho) {
    lv_label_set_text(l_khoa_td, tieu_de);
    ma_ve_khoa("", 0, 0);
    cho_kq = false;
    lv_screen_load(man_khoa);
  } else {
    ve_trong("Đang tải…");
    lv_label_set_text(l_td, tieu_de);
    lv_screen_load(man_noi_dung());
    cho_kq = true;
    lan_hoi = millis();
    app_hoi(ten_app, can_pin ? pin : "");
  }
}

bool ma_dang_mo() { return dang_mo; }

void ma_dong() {
  dang_mo = false;
  mo_khoa = false;
  cho_kq = false;
  n_pin = 0;
  memset(pin, 0, sizeof pin);
  if (kq) memset(kq, 0, sizeof(KetQuaApp));     // số dư quỹ không nằm lại trong RAM
  if (man_ds) ve_trong("");
  gd_ve_man_chinh();
}

static void nhan_kq() {
  if (!app_lay(kq)) return;
  if (strcmp(kq->ten, ten_app) != 0) return;
  cho_kq = false;
  lan_hoi = millis();
  if (kq->ma == 200) {
    if (!mo_khoa) { mo_khoa = true; lv_screen_load(man_noi_dung()); }
    if (can_pin && n_pin == 4) { memcpy(pin_nho, pin, sizeof pin_nho); pin_luc = millis(); }
    co_so = co_so || !kq->dang_tinh;
    if (!kq->dang_tinh) snprintf(cap_nhat_cuoi, sizeof cap_nhat_cuoi, "%s", kq->cap_nhat);
    if (!kq->dang_tinh || !co_so) ma_ve(*kq);
    hoi_sau = kq->dang_tinh ? DANG_TINH_MS : HOI_LAI_MS;
    return;
  }
  hoi_sau = LOI_MS;
  char b[96];
  if (can_pin && (!mo_khoa || kq->ma == 403 || kq->ma == 429)) {
    // Đang ở (hoặc phải quay về) màn khoá.
    if (mo_khoa) { mo_khoa = false; lv_label_set_text(l_khoa_td, tieu_de); lv_screen_load(man_khoa); }
    memset(pin, 0, sizeof pin);
    if (kq->ma == 403 || kq->ma == 429) pin_nho[0] = 0;   // mã nhớ đã bị đổi trên server
    if (kq->ma == 403) snprintf(b, sizeof b, "Sai mã · còn %d lần thử", kq->con);
    else if (kq->ma == 429) snprintf(b, sizeof b, "Sai quá nhiều lần · thử lại sau %d phút", (kq->khoa_giay + 59) / 60);
    else if (kq->ma == 503) snprintf(b, sizeof b, "Server chưa đặt mã (MAN_HINH_PIN)");
    else if (kq->ma == 401) snprintf(b, sizeof b, "Sai token · nhập lại trong Cài đặt");
    else snprintf(b, sizeof b, "Mất kết nối (%d) · nhập lại để thử", kq->ma);
    ma_ve_khoa(b, kq->ma == 403 || kq->ma == 429 || kq->ma == 401 ? 1 : 2, 0);
    return;
  }
  if (kq->ma == 401) snprintf(b, sizeof b, "Sai token");
  else if (kq->ma == 503) snprintf(b, sizeof b, "Server chưa bật cửa màn hình");
  else if (kq->ma == 404) snprintf(b, sizeof b, "Server chưa có app này");
  else snprintf(b, sizeof b, "Mất kết nối (%d)", kq->ma);
  if (co_so) bao_loi_goc(b);
  else ve_trong(b);
}

void ma_chay() {
  if (!dang_mo) return;
  if (lv_display_get_inactive_time(nullptr) > TU_DONG_MS) { ma_dong(); return; }
  nhan_kq();
  if (!mo_khoa) return;                         // màn khoá: chỉ hỏi khi đủ 4 số
  uint32_t qua = millis() - lan_hoi;
  if ((!cho_kq && qua > hoi_sau) || (cho_kq && qua > 30000)) {
    cho_kq = true;
    lan_hoi = millis();
    app_hoi(ten_app, can_pin ? pin : "");
  }
}
