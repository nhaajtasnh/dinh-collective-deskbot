// App Đèn — xem man_den.h. Màn chỉ dựng lần đầu mở app (LVGL nằm PSRAM, 2.1.1).
#include "man_den.h"
#include "giao_dien.h"
#include <lvgl.h>
#include "esp_heap_caps.h"

LV_FONT_DECLARE(font_vn_11);
LV_FONT_DECLARE(font_vn_12b);
LV_FONT_DECLARE(font_vn_14);
LV_FONT_DECLARE(font_vn_16b);
LV_FONT_DECLARE(font_td_26b);

// Cùng bảng màu ESSENSE Gray với giao_dien.cpp / man_app.cpp.
#define E_NEN   lv_color_hex(0xDDDDDD)
#define E_MUC   lv_color_hex(0x42423F)
#define E_SO    lv_color_hex(0x222221)
#define E_MO    lv_color_hex(0x7C7C78)
#define E_KE    lv_color_hex(0xEEEEEC)
#define E_CAM   lv_color_hex(0x9A5209)
#define E_LINK  lv_color_hex(0x1F74C9)
#define V_VANG  lv_color_hex(0xF5C542)   // bóng đèn đang sáng (như Apple Home)
#define O_TAT   lv_color_hex(0x6E6D69)   // ô đèn tắt: sẫm, chữ trắng
#define O_MAT   lv_color_hex(0xC9C9C6)   // ô đèn không nối được: xám nhạt

static const uint32_t TU_DONG_MS = 2UL * 60 * 1000;   // không chạm 2 phút: về màn chính
static const uint32_t KEO_MS = 400;                   // kéo thanh sáng: gửi tối đa ~2,5 lệnh/giây

static const char *CT_TEN[] = {"Ấm", "Dịu", "Tự nhiên", "Trắng"};
static const int CT_K[] = {2700, 3500, 4500, 6000};
static const int N_CT = 4;
static const uint32_t MAU[] = {0xFF5A2E, 0xFFB000, 0x3FC46E, 0x2F7BFF, 0xB050FF};
static const int N_MAU = 5;

static DsDen *ds;                 // bản chép trạng thái (PSRAM)
static bool dang_mo = false;
static uint32_t phien_ve = 0xFFFFFFFF;
static uint32_t lan_keo = 0;
static int dang_chinh = -1;       // một đèn (chỉ số) của ô đang mở ở màn chỉnh; -1 = ở danh sách

// Nhóm đèn (3.1.0): đèn CÙNG phòng + CÙNG tên (không phân biệt hoa thường) gộp thành một ô,
// như một đèn nhiều bóng bên Apple Home ("Office Light" = 2 bóng). Ô điều khiển mọi bóng trong
// nhóm. Tính lại mỗi lần vẽ; chỉ số đèn không đổi (đèn mới chỉ thêm vào cuối) nên an toàn.
struct Nhom { int8_t phong; int n; int8_t d[DEN_TOI_DA]; };
static Nhom nhom[DEN_TOI_DA];
static int n_nhom;
static int8_t nhom_cua[DEN_TOI_DA];

static void tinh_nhom() {
  n_nhom = 0;
  for (int i = 0; i < ds->n; i++) {
    int g = 0;
    while (g < n_nhom && !(nhom[g].phong == ds->d[i].phong &&
                           !strcasecmp(ds->d[nhom[g].d[0]].ten, ds->d[i].ten))) g++;
    if (g == n_nhom) { nhom[g].phong = ds->d[i].phong; nhom[g].n = 0; n_nhom++; }
    nhom[g].d[nhom[g].n++] = i;
    nhom_cua[i] = g;
  }
}

// Đèn đại diện của nhóm: bóng đang nối + đang bật trước, rồi bóng đang nối, rồi bóng đầu.
static int dai_dien(int g) {
  const Nhom &n = nhom[g];
  for (int k = 0; k < n.n; k++) if (ds->d[n.d[k]].noi && ds->d[n.d[k]].bat) return n.d[k];
  for (int k = 0; k < n.n; k++) if (ds->d[n.d[k]].noi) return n.d[k];
  return n.d[0];
}
static bool nhom_bat(int g) {
  for (int k = 0; k < nhom[g].n; k++) { const Den &d = ds->d[nhom[g].d[k]]; if (d.noi && d.bat) return true; }
  return false;
}
static int nhom_noi(int g) {
  int c = 0;
  for (int k = 0; k < nhom[g].n; k++) c += ds->d[nhom[g].d[k]].noi;
  return c;
}

// ── Tiện ích vẽ ──────────────────────────────────────────────────────────────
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
  lv_obj_add_flag(o, LV_OBJ_FLAG_EVENT_BUBBLE);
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

static void bong(lv_obj_t *o, int rong, int y, lv_opa_t opa) {
  lv_obj_set_style_shadow_color(o, E_MUC, 0);
  lv_obj_set_style_shadow_width(o, rong, 0);
  lv_obj_set_style_shadow_offset_y(o, y, 0);
  lv_obj_set_style_shadow_opa(o, opa, 0);
}

static void an(lv_obj_t *o, bool a) {
  if (a) lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN); else lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static lv_obj_t *man_co_dau(const char *ve, lv_event_cb_t cb, lv_obj_t **td, lv_obj_t **tt) {
  lv_obj_t *m = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(m, E_NEN, 0);
  lv_obj_set_style_pad_all(m, 0, 0);
  lv_obj_remove_flag(m, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *l = nhan(m, &font_vn_14, E_LINK, 16, 10);
  lv_label_set_text(l, ve);
  lv_obj_add_flag(l, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(l, 12);
  lv_obj_add_event_cb(l, cb, LV_EVENT_CLICKED, nullptr);
  *td = nhan(m, &font_td_26b, E_SO, 16, 30, 250);
  *tt = nhan(m, &font_vn_11, E_MO, 164, 44, 300);
  lv_obj_set_style_text_align(*tt, LV_TEXT_ALIGN_RIGHT, 0);
  return m;
}

// Màu gần đúng của ánh sáng trắng theo K (bảng Tanner Helland), nội suy tuyến tính.
static lv_color_t mau_ct(int k) {
  static const int K[] = {1700, 2700, 3500, 4500, 6000, 6500};
  static const uint32_t C[] = {0xFF7900, 0xFFA957, 0xFFC489, 0xFFDBBA, 0xFFF3EF, 0xFFF9FD};
  if (k <= K[0]) return lv_color_hex(C[0]);
  for (int i = 1; i < 6; i++) {
    if (k <= K[i]) {
      lv_opa_t t = (lv_opa_t)(255 * (k - K[i - 1]) / (K[i] - K[i - 1]));
      return lv_color_mix(lv_color_hex(C[i]), lv_color_hex(C[i - 1]), t);
    }
  }
  return lv_color_hex(C[5]);
}

// ══ Màn danh sách (kiểu Apple Home) ════════════════════════════════════════════
static lv_obj_t *man_ds, *l_td_ds, *l_tt_ds, *cuon;
struct O { lv_obj_t *o, *tron, *dau, *de, *ten, *tt; };
static O o_den[DEN_TOI_DA];       // theo nhóm (một ô mỗi nhóm)
static lv_obj_t *nut_phong[PHONG_TOI_DA + 1], *l_nut_phong[PHONG_TOI_DA + 1];
static int8_t phong_nut[PHONG_TOI_DA + 1];
static int n_nut_phong;
static lv_obj_t *the_trong, *l_trong, *nut_do;

static void bam_ve_chinh(lv_event_t *) { md_dong(); }
static void bam_do_lai(lv_event_t *) { den_tim_lai(); }

static void bam_o(lv_event_t *e) {
  int g = (intptr_t)lv_event_get_user_data(e);
  if (g >= n_nhom) return;
  bool moi = !nhom_bat(g);
  for (int k = 0; k < nhom[g].n; k++) if (ds->d[nhom[g].d[k]].noi) den_bat(nhom[g].d[k], moi);
}
static void giu_o(lv_event_t *e) {
  int g = (intptr_t)lv_event_get_user_data(e);
  if (g < n_nhom) md_mo_den(nhom[g].d[0]);
}

static bool phong_co_bat(int p) {
  for (int i = 0; i < ds->n; i++) if (ds->d[i].phong == p && ds->d[i].noi && ds->d[i].bat) return true;
  return false;
}
static void bam_phong(lv_event_t *e) {
  int p = (intptr_t)lv_event_get_user_data(e);
  den_bat_phong(p, !phong_co_bat(p));
}

// Bóng đèn nhỏ: đầu tròn + đế, nằm trong vòng tròn màu.
static void tao_o(lv_obj_t *cha, int i, int x, int y) {
  O &t = o_den[i];
  t.o = khoi(cha, x, y, 140, 52, lv_color_white(), 14);
  lv_obj_add_flag(t.o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(t.o, LV_OBJ_FLAG_EVENT_BUBBLE);
  lv_obj_add_flag(t.o, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
  lv_obj_set_style_transform_scale(t.o, 245, LV_STATE_PRESSED);
  lv_obj_set_style_transform_pivot_x(t.o, 70, 0);
  lv_obj_set_style_transform_pivot_y(t.o, 26, 0);
  bong(t.o, 10, 2, 25);
  lv_obj_add_event_cb(t.o, bam_o, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)i);
  lv_obj_add_event_cb(t.o, giu_o, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)i);
  t.tron = khoi(t.o, 9, 11, 30, 30, V_VANG, 15);
  t.dau = khoi(t.tron, 9, 5, 12, 12, lv_color_white(), 6);
  t.de = khoi(t.tron, 12, 18, 6, 6, lv_color_white(), 2);
  t.ten = nhan(t.o, &font_vn_12b, E_SO, 46, 9, 90);
  t.tt = nhan(t.o, &font_vn_11, E_MO, 46, 27, 90);
}

static void ve_o(int g) {
  const Den &d = ds->d[dai_dien(g)];
  O &t = o_den[g];
  int n = nhom[g].n, noi = nhom_noi(g);
  bool sang = d.noi && d.bat;
  lv_color_t nen = sang ? lv_color_white() : d.noi ? O_TAT : O_MAT;
  lv_obj_set_style_bg_color(t.o, nen, 0);
  lv_obj_set_style_bg_color(t.tron, sang ? V_VANG : d.noi ? lv_color_hex(0x5A5955) : lv_color_hex(0xB7B7B4), 0);
  lv_color_t bong_den = sang ? lv_color_white() : d.noi ? lv_color_hex(0xC9A944) : lv_color_hex(0xDCDCDA);
  lv_obj_set_style_bg_color(t.dau, bong_den, 0);
  lv_obj_set_style_bg_color(t.de, bong_den, 0);
  lv_obj_set_style_text_color(t.ten, sang ? E_SO : d.noi ? lv_color_white() : E_MUC, 0);
  lv_obj_set_style_text_color(t.tt, sang ? E_MO : d.noi ? lv_color_hex(0xD6D6D3) : E_MO, 0);
  lv_label_set_text(t.ten, d.ten);
  if (!d.noi) lv_label_set_text(t.tt, "Không nối được");
  else if (n > 1 && noi < n) lv_label_set_text_fmt(t.tt, "%d/%d bóng nối được", noi, n);
  else if (d.bat) {
    int bat = 0;
    for (int k = 0; k < n; k++) bat += ds->d[nhom[g].d[k]].noi && ds->d[nhom[g].d[k]].bat;
    if (n > 1 && bat < n) lv_label_set_text_fmt(t.tt, "%d/%d bóng bật · %d%%", bat, n, d.sang);
    else if (n > 1) lv_label_set_text_fmt(t.tt, "%d bóng · %d%%", n, d.sang);
    else lv_label_set_text_fmt(t.tt, "%d%%", d.sang);
  } else if (n > 1) lv_label_set_text_fmt(t.tt, "%d bóng · Tắt", n);
  else lv_label_set_text(t.tt, "Tắt");
}

static void ve_nut_phong() {
  for (int k = 0; k < n_nut_phong; k++)
    lv_label_set_text(l_nut_phong[k], phong_co_bat(phong_nut[k]) ? "Tắt hết" : "Bật hết");
}

// Dựng lại các mục phòng + ô đèn (khi danh sách đèn / tên / phòng đổi).
static void dung_ds() {
  tinh_nhom();
  lv_obj_clean(cuon);
  for (int i = 0; i < DEN_TOI_DA; i++) o_den[i].o = nullptr;
  n_nut_phong = 0;
  int y = 0;
  for (int p = 0; p <= ds->n_phong; p++) {
    int ph = p < ds->n_phong ? p : -1;          // mục cuối: đèn chưa xếp phòng
    int co = 0;
    for (int g = 0; g < n_nhom; g++) if (nhom[g].phong == ph) co++;
    if (!co) continue;
    lv_obj_t *l = nhan(cuon, &font_vn_16b, E_SO, 0, y + 4, 300);
    lv_label_set_text(l, ph >= 0 ? ds->phong[ph] : (ds->n_phong ? "Chưa xếp phòng" : "Tất cả đèn"));
    lv_obj_t *nut = khoi(cuon, 448 - 76, y, 76, 28, lv_color_white(), 14);
    lv_obj_add_flag(nut, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(nut, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_set_ext_click_area(nut, 6);
    lv_obj_set_style_bg_color(nut, E_KE, LV_STATE_PRESSED);
    bong(nut, 6, 1, 25);
    lv_obj_add_event_cb(nut, bam_phong, LV_EVENT_CLICKED, (void *)(intptr_t)ph);
    lv_obj_t *ln = lv_label_create(nut);
    lv_obj_set_style_text_font(ln, &font_vn_12b, 0);
    lv_obj_set_style_text_color(ln, E_MUC, 0);
    lv_obj_center(ln);
    nut_phong[n_nut_phong] = nut;
    l_nut_phong[n_nut_phong] = ln;
    phong_nut[n_nut_phong++] = ph;
    y += 36;
    int k = 0;
    for (int g = 0; g < n_nhom; g++) {
      if (nhom[g].phong != ph) continue;
      tao_o(cuon, g, (k % 3) * 154, y + (k / 3) * 60);
      k++;
    }
    y += ((k + 2) / 3) * 60 + 8;
  }
  if (ds->n) {
    lv_obj_t *g = nhan(cuon, &font_vn_11, E_MO, 0, y, 448);
    lv_obj_set_height(g, LV_SIZE_CONTENT);
    lv_label_set_long_mode(g, LV_LABEL_LONG_WRAP);
    lv_label_set_text(g, "Chạm ô để bật/tắt, giữ lâu để chỉnh độ sáng và màu. Đặt tên đèn, xếp phòng "
                         "(đặt trùng tên trong một phòng để gộp nhiều bóng thành một ô): mở "
                         "deskbot.local/den trên điện thoại cùng Wi-Fi (mã như Chụp màn).");
  }
  for (int g = 0; g < n_nhom; g++) if (o_den[g].o) ve_o(g);
  ve_nut_phong();
}

static void tao_ds() {
  man_ds = man_co_dau("‹ Màn chính", bam_ve_chinh, &l_td_ds, &l_tt_ds);
  lv_label_set_text(l_td_ds, "Đèn");
  lv_obj_set_width(l_tt_ds, 250);
  lv_obj_set_x(l_tt_ds, 150);
  lv_obj_t *dl = nhan(man_ds, &font_vn_11, E_LINK, 412, 44, 52);
  lv_obj_set_style_text_align(dl, LV_TEXT_ALIGN_RIGHT, 0);
  lv_label_set_text(dl, "Dò lại");
  lv_obj_add_flag(dl, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(dl, 10);
  lv_obj_add_event_cb(dl, bam_do_lai, LV_EVENT_CLICKED, nullptr);

  cuon = lv_obj_create(man_ds);
  lv_obj_set_pos(cuon, 0, 68);
  lv_obj_set_size(cuon, 480, 252);
  lv_obj_set_style_bg_opa(cuon, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(cuon, 0, 0);
  lv_obj_set_style_pad_hor(cuon, 16, 0);
  lv_obj_set_style_pad_top(cuon, 2, 0);
  lv_obj_set_style_pad_bottom(cuon, 14, 0);
  lv_obj_set_scroll_dir(cuon, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(cuon, LV_SCROLLBAR_MODE_ACTIVE);

  // Chưa có đèn nào: thẻ lời nhắn + nút Dò lại.
  the_trong = khoi(man_ds, 16, 70, 448, 234, lv_color_white(), 14);
  lv_obj_remove_flag(the_trong, LV_OBJ_FLAG_EVENT_BUBBLE);
  l_trong = nhan(the_trong, &font_vn_14, E_SO, 16, 16, 416);
  lv_obj_set_height(l_trong, LV_SIZE_CONTENT);
  lv_label_set_long_mode(l_trong, LV_LABEL_LONG_WRAP);
  nut_do = khoi(the_trong, 16, 174, 200, 44, E_KE, 10);
  lv_obj_add_flag(nut_do, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_color(nut_do, lv_color_hex(0xE3E3E1), LV_STATE_PRESSED);
  lv_obj_add_event_cb(nut_do, bam_do_lai, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *lt = lv_label_create(nut_do);
  lv_obj_set_style_text_font(lt, &font_vn_16b, 0);
  lv_obj_set_style_text_color(lt, E_SO, 0);
  lv_label_set_text(lt, "Dò lại đèn");
  lv_obj_center(lt);
}

static void ve_ds() {
  int noi = 0;
  for (int i = 0; i < ds->n; i++) noi += ds->d[i].noi;
  if (ds->loi[0]) {
    lv_label_set_text(l_tt_ds, ds->loi);
    lv_obj_set_style_text_color(l_tt_ds, E_CAM, 0);
  } else {
    if (ds->dang_quet) lv_label_set_text_fmt(l_tt_ds, "%d đèn · đang dò", ds->n);
    else if (noi < ds->n) lv_label_set_text_fmt(l_tt_ds, "%d/%d đèn nối được", noi, ds->n);
    else lv_label_set_text_fmt(l_tt_ds, "%d đèn", ds->n);
    lv_obj_set_style_text_color(l_tt_ds, E_MO, 0);
  }
  bool trong = ds->n == 0;
  an(the_trong, !trong);
  an(cuon, trong);
  if (trong) {
    const char *chu = ds->tinh == DEN_MAT ? "Mất Wi-Fi, đang thử lại."
        : ds->tinh == DEN_KHONG_THAY && !ds->dang_quet
            ? "Không thấy đèn nào. Kiểm tra đèn đang có điện, đã bật LAN Control trong app Yeelight, "
              "và cùng Wi-Fi với deskbot (Cài đặt › Wi-Fi)."
            : "Đang tìm đèn Yeelight trong mạng Wi-Fi…";
    lv_label_set_text(l_trong, chu);
    an(nut_do, ds->dang_quet || ds->tinh == DEN_CHUA || ds->tinh == DEN_DANG_TIM);
    return;
  }
  if (ds->phien != phien_ve) { phien_ve = ds->phien; dung_ds(); return; }
  tinh_nhom();
  for (int g = 0; g < n_nhom; g++) if (o_den[g].o) ve_o(g);
  ve_nut_phong();
}

// ══ Màn chỉnh một đèn ═════════════════════════════════════════════════════════
static lv_obj_t *man_den, *l_td_den, *l_tt_den, *nut_nguon, *cung, *gach, *l_bat, *l_phu;
static lv_obj_t *l_sang_so, *tr_sang, *l_mau_td, *o_ct[N_CT], *o_mau[N_MAU], *l_ct_td, *phu_mat;

// Màn chỉnh mở cho cả nhóm của đèn dang_chinh: mọi lệnh gửi tới từng bóng đang nối trong nhóm.
static int nhom_chinh() {
  if (dang_chinh < 0 || dang_chinh >= ds->n) return -1;
  tinh_nhom();
  return nhom_cua[dang_chinh];
}
static bool chinh_noi() { int g = nhom_chinh(); return g >= 0 && nhom_noi(g) > 0; }
#define MOI_BONG(lenh) do { int g_ = nhom_chinh(); if (g_ < 0) break; \
    for (int k_ = 0; k_ < nhom[g_].n; k_++) { int i = nhom[g_].d[k_]; if (ds->d[i].noi) { lenh; } } } while (0)
static void bam_ve_ds(lv_event_t *) { dang_chinh = -1; ve_ds(); lv_screen_load(man_ds); }
static void bam_nguon(lv_event_t *) {
  if (!chinh_noi()) return;
  bool moi = !nhom_bat(nhom_chinh());
  MOI_BONG(den_bat(i, moi));
}
static void bam_ct(lv_event_t *e) { int k = CT_K[(intptr_t)lv_event_get_user_data(e)]; MOI_BONG(den_ct(i, k)); }
static void bam_mau(lv_event_t *e) { uint32_t m = MAU[(intptr_t)lv_event_get_user_data(e)]; MOI_BONG(den_mau(i, m)); }
static void bam_nhay(lv_event_t *) { MOI_BONG(den_nhay(i)); }

// Nhóm nhiều bóng: mỗi bóng một nút nhỏ dưới nút nguồn — chạm bật/tắt riêng bóng đó,
// giữ lâu thì riêng bóng đó nháy (biết bóng nào là "Bóng 1").
#define CHIP_TOI_DA 4
static lv_obj_t *chip[CHIP_TOI_DA], *l_chip[CHIP_TOI_DA];
static int chip_den(int k) {
  int g = nhom_chinh();
  return g >= 0 && k < nhom[g].n ? nhom[g].d[k] : -1;
}
static void bam_chip(lv_event_t *e) {
  int i = chip_den((intptr_t)lv_event_get_user_data(e));
  if (i >= 0 && ds->d[i].noi) den_bat(i, !ds->d[i].bat);
}
static void giu_chip(lv_event_t *e) {
  int i = chip_den((intptr_t)lv_event_get_user_data(e));
  if (i >= 0 && ds->d[i].noi) den_nhay(i);
}
static void keo_sang(lv_event_t *e) {
  int v = lv_slider_get_value(tr_sang);
  lv_label_set_text_fmt(l_sang_so, "%d%%", v);
  if (!chinh_noi()) return;
  bool tha = lv_event_get_code(e) == LV_EVENT_RELEASED;
  if (tha || millis() - lan_keo > KEO_MS) { lan_keo = millis(); MOI_BONG(den_sang(i, v)); }
}

// Ô tròn chọn được (ánh sáng trắng / màu): viền đậm khi đang chọn.
static lv_obj_t *o_tron(lv_obj_t *cha, int x, int y, int d, lv_color_t m, lv_event_cb_t cb, int i) {
  lv_obj_t *o = khoi(cha, x, y, d, d, m, d / 2);
  lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(o, 4);
  lv_obj_set_style_border_color(o, E_KE, 0);
  lv_obj_set_style_border_width(o, 1, 0);
  lv_obj_set_style_transform_scale(o, 230, LV_STATE_PRESSED);
  lv_obj_set_style_transform_pivot_x(o, d / 2, 0);
  lv_obj_set_style_transform_pivot_y(o, d / 2, 0);
  lv_obj_add_event_cb(o, cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
  return o;
}

static void chon(lv_obj_t *o, bool c) {
  lv_obj_set_style_border_color(o, c ? E_SO : E_KE, 0);
  lv_obj_set_style_border_width(o, c ? 3 : 1, 0);
}

static void tao_den() {
  man_den = man_co_dau("‹ Đèn", bam_ve_ds, &l_td_den, &l_tt_den);

  // ── Trái: nút nguồn lớn ──
  lv_obj_t *the = khoi(man_den, 16, 70, 208, 234, lv_color_white(), 14);
  bong(the, 16, 3, 30);
  nut_nguon = khoi(the, 44, 20, 120, 120, E_KE, 60);
  lv_obj_add_flag(nut_nguon, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_transform_scale(nut_nguon, 240, LV_STATE_PRESSED);
  lv_obj_set_style_transform_pivot_x(nut_nguon, 60, 0);
  lv_obj_set_style_transform_pivot_y(nut_nguon, 60, 0);
  lv_obj_add_event_cb(nut_nguon, bam_nguon, LV_EVENT_CLICKED, nullptr);
  cung = lv_arc_create(nut_nguon);              // biểu tượng nguồn: cung hở trên + gạch đứng
  lv_obj_set_size(cung, 48, 48);
  lv_obj_center(cung);
  lv_arc_set_bg_angles(cung, 300, 240);
  lv_obj_set_style_arc_width(cung, 5, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(cung, true, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(cung, LV_OPA_TRANSP, LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(cung, LV_OPA_TRANSP, LV_PART_KNOB);
  lv_obj_set_style_pad_all(cung, 0, LV_PART_KNOB);
  lv_obj_remove_flag(cung, LV_OBJ_FLAG_CLICKABLE);
  gach = khoi(nut_nguon, 57, 30, 6, 30, E_MO, 3);
  l_bat = nhan(the, &font_vn_16b, E_SO, 8, 152, 192);
  lv_obj_set_style_text_align(l_bat, LV_TEXT_ALIGN_CENTER, 0);
  l_phu = nhan(the, &font_vn_11, E_MO, 8, 176, 192);
  lv_obj_set_style_text_align(l_phu, LV_TEXT_ALIGN_CENTER, 0);
  for (int k = 0; k < CHIP_TOI_DA; k++) {
    chip[k] = khoi(the, 0, 172, 40, 26, E_KE, 13);
    lv_obj_add_flag(chip[k], LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(chip[k], LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_set_style_transform_scale(chip[k], 235, LV_STATE_PRESSED);
    lv_obj_add_event_cb(chip[k], bam_chip, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)k);
    lv_obj_add_event_cb(chip[k], giu_chip, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)k);
    l_chip[k] = lv_label_create(chip[k]);
    lv_obj_set_style_text_font(l_chip[k], &font_vn_11, 0);
    lv_obj_center(l_chip[k]);
    an(chip[k], true);
  }
  lv_obj_t *nh = nhan(the, &font_vn_11, E_LINK, 8, 209, 192);
  lv_obj_set_style_text_align(nh, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(nh, "Nháy để tìm đèn này");   // nhóm: cả nhóm cùng nháy
  lv_obj_add_flag(nh, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(nh, 8);
  lv_obj_add_event_cb(nh, bam_nhay, LV_EVENT_CLICKED, nullptr);

  // ── Phải: độ sáng · ánh sáng trắng · màu ──
  lv_obj_t *tp = khoi(man_den, 236, 70, 228, 234, lv_color_white(), 14);
  bong(tp, 16, 3, 30);
  lv_label_set_text(nhan(tp, &font_vn_14, E_SO, 16, 14), "Độ sáng");
  l_sang_so = nhan(tp, &font_vn_12b, E_MO, 140, 15, 72);
  lv_obj_set_style_text_align(l_sang_so, LV_TEXT_ALIGN_RIGHT, 0);
  tr_sang = lv_slider_create(tp);
  lv_obj_set_size(tr_sang, 180, 6);
  lv_obj_set_pos(tr_sang, 24, 48);
  lv_slider_set_range(tr_sang, 1, 100);
  lv_obj_set_ext_click_area(tr_sang, 16);
  lv_obj_set_style_bg_color(tr_sang, lv_color_hex(0xE3E3E1), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(tr_sang, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(tr_sang, E_MUC, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(tr_sang, lv_color_white(), LV_PART_KNOB);
  lv_obj_set_style_pad_all(tr_sang, 8, LV_PART_KNOB);
  lv_obj_set_style_shadow_width(tr_sang, 6, LV_PART_KNOB);
  lv_obj_set_style_shadow_opa(tr_sang, 60, LV_PART_KNOB);
  lv_obj_set_style_shadow_color(tr_sang, E_MUC, LV_PART_KNOB);
  lv_obj_add_event_cb(tr_sang, keo_sang, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_add_event_cb(tr_sang, keo_sang, LV_EVENT_RELEASED, nullptr);

  khoi(tp, 16, 74, 196, 1, E_KE, 0);
  l_ct_td = nhan(tp, &font_vn_11, E_MO, 16, 82);
  lv_label_set_text(l_ct_td, "Ánh sáng trắng");
  for (int i = 0; i < N_CT; i++) {
    int x = 16 + i * 52;
    o_ct[i] = o_tron(tp, x + 5, 102, 38, mau_ct(CT_K[i]), bam_ct, i);
    lv_obj_t *l = nhan(tp, &font_vn_11, E_MUC, x - 2, 144, 52);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(l, CT_TEN[i]);
  }
  l_mau_td = nhan(tp, &font_vn_11, E_MO, 16, 168);
  lv_label_set_text(l_mau_td, "Màu");
  for (int i = 0; i < N_MAU; i++)
    o_mau[i] = o_tron(tp, 16 + i * 40, 188, 32, lv_color_hex(MAU[i]), bam_mau, i);
  phu_mat = khoi(tp, 0, 0, 228, 234, lv_color_white(), 14);
  lv_obj_t *lm = nhan(phu_mat, &font_vn_14, E_SO, 16, 16, 196);
  lv_obj_set_height(lm, LV_SIZE_CONTENT);
  lv_label_set_long_mode(lm, LV_LABEL_LONG_WRAP);
  lv_label_set_text(lm, "Không nối được đèn này. Đèn còn điện và LAN Control còn bật không? Bo tự thử lại.");
}

static void ve_den() {
  int g = nhom_chinh();
  if (g < 0) return;
  const Den &t = ds->d[dai_dien(g)];
  int n = nhom[g].n, noi = nhom_noi(g);
  bool ok = t.noi;
  bool co_ct = false, co_mau = false;      // nhóm: hiện ô màu nếu có bóng làm được
  for (int k = 0; k < n; k++) { co_ct |= ds->d[nhom[g].d[k]].co_ct; co_mau |= ds->d[nhom[g].d[k]].co_mau; }
  lv_label_set_text(l_td_den, t.ten);
  if (ds->loi[0]) {
    lv_label_set_text(l_tt_den, ds->loi);
    lv_obj_set_style_text_color(l_tt_den, E_CAM, 0);
  } else {
    const char *ph = t.phong >= 0 ? ds->phong[t.phong] : "Chưa xếp phòng";
    if (n == 1) lv_label_set_text_fmt(l_tt_den, "%s · %s", ph, t.ip);
    else if (noi < n) lv_label_set_text_fmt(l_tt_den, "%s · %d/%d bóng nối được", ph, noi, n);
    else lv_label_set_text_fmt(l_tt_den, "%s · %d bóng", ph, n);
    lv_obj_set_style_text_color(l_tt_den, E_MO, 0);
  }
  // Nút nguồn: bật = tô màu ánh đèn + quầng sáng; tắt / mất kết nối = xám.
  lv_color_t anh = t.che_do == 1 ? lv_color_mix(lv_color_hex(t.rgb), lv_color_white(), 200) : mau_ct(t.ct);
  bool sang = ok && t.bat;
  lv_obj_set_style_bg_color(nut_nguon, sang ? anh : E_KE, 0);
  lv_obj_set_style_shadow_color(nut_nguon, anh, 0);
  lv_obj_set_style_shadow_width(nut_nguon, sang ? 36 : 0, 0);
  lv_obj_set_style_shadow_spread(nut_nguon, sang ? 4 : 0, 0);
  lv_obj_set_style_shadow_opa(nut_nguon, sang ? 200 : 0, 0);
  lv_color_t mau_bt = sang ? E_SO : ok ? E_MUC : lv_color_hex(0xB4B4B2);
  lv_obj_set_style_arc_color(cung, mau_bt, LV_PART_MAIN);
  lv_obj_set_style_bg_color(gach, mau_bt, 0);
  lv_obj_set_style_border_width(nut_nguon, sang ? 0 : 1, 0);
  lv_obj_set_style_border_color(nut_nguon, lv_color_hex(0xE3E3E1), 0);
  if (!ok) { lv_label_set_text(l_bat, "Không nối được"); lv_label_set_text(l_phu, ""); }
  else if (t.bat) {
    lv_label_set_text(l_bat, "Đang bật");
    if (t.che_do == 1) lv_label_set_text_fmt(l_phu, "Độ sáng %d%% · màu", t.sang);
    else lv_label_set_text_fmt(l_phu, "Độ sáng %d%% · %dK", t.sang, t.ct);
  } else { lv_label_set_text(l_bat, "Đang tắt"); lv_label_set_text(l_phu, "Chạm để bật"); }

  if (!lv_obj_has_state(tr_sang, LV_STATE_PRESSED)) {   // đang kéo thì không giật thanh về số cũ
    lv_slider_set_value(tr_sang, t.sang > 0 ? t.sang : 1, LV_ANIM_OFF);
    lv_label_set_text_fmt(l_sang_so, "%d%%", t.sang > 0 ? t.sang : 1);
  }
  an(l_ct_td, !co_ct);
  for (int i = 0; i < N_CT; i++) {
    int lech = t.ct - CT_K[i];
    chon(o_ct[i], sang && t.che_do == 2 && lech > -300 && lech < 300);
    an(o_ct[i], !co_ct);
  }
  an(l_mau_td, !co_mau);
  for (int i = 0; i < N_MAU; i++) {
    an(o_mau[i], !co_mau);
    chon(o_mau[i], sang && t.che_do == 1 && t.rgb == MAU[i]);
  }
  // Nút từng bóng (chỉ khi nhóm ≥ 2 bóng; dòng phụ nhường chỗ, số % đã có ở thanh sáng).
  int nc = n > 1 ? (n < CHIP_TOI_DA ? n : CHIP_TOI_DA) : 0;
  int rong = nc ? (192 - (nc - 1) * 6) / nc : 0;
  if (rong > 72) rong = 72;
  int x0 = 8 + (192 - (nc * rong + (nc - 1) * 6)) / 2;
  for (int k = 0; k < CHIP_TOI_DA; k++) {
    an(chip[k], k >= nc);
    if (k >= nc) continue;
    const Den &b = ds->d[nhom[g].d[k]];
    bool bs = b.noi && b.bat;
    lv_obj_set_pos(chip[k], x0 + k * (rong + 6), 179);
    lv_obj_set_size(chip[k], rong, 24);
    lv_obj_set_style_transform_pivot_x(chip[k], rong / 2, 0);
    lv_obj_set_style_transform_pivot_y(chip[k], 12, 0);
    lv_obj_set_style_bg_color(chip[k], bs ? V_VANG : E_KE, 0);
    lv_obj_set_style_text_color(l_chip[k], bs ? E_SO : b.noi ? E_MUC : lv_color_hex(0xB4B4B2), 0);
    lv_label_set_text_fmt(l_chip[k], "Bóng %d", k + 1);
  }
  an(l_phu, nc > 0);
  an(phu_mat, ok);
}

// ══ Chung ═════════════════════════════════════════════════════════════════════
void md_ve(const DsDen &moi) {
  *ds = moi;
  if (dang_chinh >= 0) ve_den(); else ve_ds();
}

static void tao_neu_chua() {
  if (man_ds) return;
  ds = (DsDen *)heap_caps_calloc(1, sizeof(DsDen), MALLOC_CAP_SPIRAM);
  tao_ds();
  tao_den();
}

void md_mo_den(int i) {
  tao_neu_chua();
  if (i < 0 || i >= ds->n) return;
  dang_chinh = i;
  ve_den();
  lv_screen_load(man_den);
}

void md_mo() {
  tao_neu_chua();
  dang_mo = true;
  dang_chinh = -1;
  den_mo(true);
  den_doc(*ds);
  phien_ve = 0xFFFFFFFF;
  ve_ds();
  lv_obj_scroll_to_y(cuon, 0, LV_ANIM_OFF);
  lv_screen_load(man_ds);
}

bool md_dang_mo() { return dang_mo; }

void md_dong() {
  dang_mo = false;
  dang_chinh = -1;
  den_mo(false);
  gd_ve_man_chinh();
}

void md_chay() {
  if (!dang_mo) return;
  if (lv_display_get_inactive_time(nullptr) > TU_DONG_MS) { md_dong(); return; }
  static DsDen *moi;
  if (!moi) moi = (DsDen *)heap_caps_calloc(1, sizeof(DsDen), MALLOC_CAP_SPIRAM);
  if (moi && den_lay(*moi)) md_ve(*moi);
}
