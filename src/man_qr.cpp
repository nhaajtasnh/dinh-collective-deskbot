// Màn QR thanh toán tại quầy (3.0.0) — xem man_qr.h.
#include "man_qr.h"
#include "giao_dien.h"
#include "man_app.h"
#include "man_den.h"
#include "chon_wifi.h"
#include <Arduino.h>
#include <lvgl.h>
#include "src/libs/qrcode/qrcodegen.h"   // qrcodegen đi kèm LVGL (LV_USE_QRCODE)

LV_FONT_DECLARE(font_vn_11);
LV_FONT_DECLARE(font_vn_12b);
LV_FONT_DECLARE(font_vn_14);
LV_FONT_DECLARE(font_vn_16);
LV_FONT_DECLARE(font_vn_16b);
LV_FONT_DECLARE(font_vn_20);
LV_FONT_DECLARE(font_td_26b);
LV_FONT_DECLARE(font_tien_28b);
LV_FONT_DECLARE(font_so_56);
extern "C" const lv_image_dsc_t logo_qr;

// Cùng bảng màu ESSENSE Gray với giao_dien.cpp.
#define E_NEN   lv_color_hex(0xDDDDDD)
#define E_MUC   lv_color_hex(0x42423F)
#define E_SO    lv_color_hex(0x222221)
#define E_MO    lv_color_hex(0x7C7C78)
#define E_KE    lv_color_hex(0xEEEEEC)
#define E_XANH  lv_color_hex(0x3A7553)

static const uint32_t DA_NHAN_MS = 6000;   // màn "Đã nhận" đứng bao lâu
static const int THE = 280;                 // thẻ QR vuông bên trái
static const int QR_TOI_DA = 256;           // cạnh mã tối đa (px): chừa ≥ 3 ô trắng quanh mã
static const int COT_X = 312, COT_W = 152;  // cột chữ bên phải thẻ QR

static lv_obj_t *man, *the_qr, *cv, *im_logo, *cot;
static lv_obj_t *l_nhac, *l_tien, *l_ma, *l_tk, *l_chu_tk, *l_dem, *nut_dong;
static lv_obj_t *the_tm, *l_tm_tien, *l_tm_ma;
static lv_obj_t *the_ok, *l_ok_tien, *l_ok_ma;
static lv_draw_buf_t *buf_qr;

enum CheDo { CD_KHONG, CD_CHO, CD_DA_NHAN };
static CheDo che_do = CD_KHONG;
static char ma_hien[20], ma_an[20];         // đơn đang hiện; đơn đã bấm "Đóng" (không bật lại)
static char payload_hien[320];
static int64_t tong_hien;
static uint32_t han_ms, het_ok_ms, dem_cu;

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

static lv_obj_t *nhan(lv_obj_t *cha, const lv_font_t *f, lv_color_t m, int x, int y, int w) {
  lv_obj_t *l = lv_label_create(cha);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, m, 0);
  lv_obj_set_pos(l, x, y);
  lv_obj_set_width(l, w);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_label_set_text(l, "");
  return l;
}

static void bong(lv_obj_t *o) {
  lv_obj_set_style_shadow_color(o, E_MUC, 0);
  lv_obj_set_style_shadow_width(o, 16, 0);
  lv_obj_set_style_shadow_offset_y(o, 3, 0);
  lv_obj_set_style_shadow_opa(o, 45, 0);
}

static void tien(char *s, size_t n, int64_t v) {      // 1250000 → "1.250.000đ"
  char t[24];
  int k = snprintf(t, sizeof t, "%lld", (long long)(v < 0 ? -v : v)), j = 0;
  for (int i = 0; i < k && j < (int)n - 4; i++) {
    s[j++] = t[i];
    if ((k - i - 1) % 3 == 0 && i < k - 1) s[j++] = '.';
  }
  memcpy(s + j, "đ", 3);   // "đ" = 2 byte UTF-8 + '\0'
}

// Số tiền phải đọc được trọn vẹn, không bao giờ "…": rộng quá cột thì lùi cỡ chữ.
static void dat_tien(lv_obj_t *l, const char *s, const lv_font_t *const *co, int n, int rong) {
  const lv_font_t *f = co[n - 1];
  for (int i = 0; i < n - 1; i++) {
    lv_point_t p;
    lv_text_get_size(&p, s, co[i], 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    if (p.x <= rong) { f = co[i]; break; }
  }
  lv_obj_set_style_text_font(l, f, 0);
  lv_label_set_text(l, s);
}
static const lv_font_t *const CO_TM[] = {&font_so_56, &font_tien_28b};
static const lv_font_t *const CO_CK[] = {&font_tien_28b, &font_td_26b, &font_vn_20};

static void dong(lv_event_t *);

void mq_tao() {
  man = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(man, E_NEN, 0);
  lv_obj_set_style_pad_all(man, 0, 0);
  lv_obj_remove_flag(man, LV_OBJ_FLAG_SCROLLABLE);

  // ── Chờ chuyển khoản: thẻ QR trái + cột chữ phải ──
  the_qr = khoi(man, 16, 20, THE, THE, lv_color_white(), 22);
  bong(the_qr);
  cv = lv_canvas_create(the_qr);
  im_logo = lv_image_create(the_qr);
  lv_image_set_src(im_logo, &logo_qr);
  lv_obj_set_style_image_recolor(im_logo, E_SO, 0);
  lv_obj_set_style_image_recolor_opa(im_logo, LV_OPA_COVER, 0);

  // Cột chữ xếp dọc tự động: tài khoản dài xuống 2 dòng thì phần dưới tự lùi theo.
  cot = khoi(man, COT_X, 20, COT_W, 228, E_NEN, 0);
  lv_obj_set_style_bg_opa(cot, LV_OPA_TRANSP, 0);
  lv_obj_set_flex_flow(cot, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(cot, 2, 0);
  l_nhac = nhan(cot, &font_vn_14, E_MO, 0, 0, COT_W);
  lv_label_set_text(l_nhac, "Quét mã để chuyển khoản");
  lv_obj_set_style_margin_bottom(l_nhac, 6, 0);
  l_tien = nhan(cot, &font_tien_28b, E_SO, 0, 0, COT_W);
  lv_obj_set_style_margin_bottom(l_tien, 14, 0);
  lv_label_set_text(nhan(cot, &font_vn_11, E_MO, 0, 0, COT_W), "Mã đơn");
  l_ma = nhan(cot, &font_vn_16b, E_SO, 0, 0, COT_W);
  lv_obj_set_style_margin_bottom(l_ma, 14, 0);
  lv_label_set_text(nhan(cot, &font_vn_11, E_MO, 0, 0, COT_W), "Tài khoản nhận");
  l_tk = nhan(cot, &font_vn_12b, E_SO, 0, 0, COT_W);
  l_chu_tk = nhan(cot, &font_vn_11, E_MO, 0, 0, COT_W);

  // ── Tiền mặt: chỉ số tiền thật to ──
  the_tm = khoi(man, 16, 16, 448, 288, lv_color_white(), 22);
  bong(the_tm);
  lv_obj_t *tm_td = nhan(the_tm, &font_vn_16, E_MO, 0, 58, 448);
  lv_obj_set_style_text_align(tm_td, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(tm_td, "Khách trả tiền mặt");
  l_tm_tien = nhan(the_tm, &font_so_56, E_SO, 0, 92, 448);
  lv_obj_set_style_text_align(l_tm_tien, LV_TEXT_ALIGN_CENTER, 0);
  l_tm_ma = nhan(the_tm, &font_vn_14, E_MO, 0, 168, 448);
  lv_obj_set_style_text_align(l_tm_ma, LV_TEXT_ALIGN_CENTER, 0);

  // ── Đã nhận: vòng xanh + dấu ✓ (vẽ bằng 2 nét, font không có ký tự ✓) ──
  the_ok = khoi(man, 16, 16, 448, 288, lv_color_white(), 22);
  bong(the_ok);
  lv_obj_t *vong = khoi(the_ok, (448 - 76) / 2, 34, 76, 76, E_XANH, 38);
  static lv_point_precise_t net[] = {{22, 39}, {33, 50}, {55, 27}};
  lv_obj_t *ln = lv_line_create(vong);
  lv_line_set_points(ln, net, 3);
  lv_obj_set_style_line_width(ln, 7, 0);
  lv_obj_set_style_line_color(ln, lv_color_white(), 0);
  lv_obj_set_style_line_rounded(ln, true, 0);
  lv_obj_t *ok_td = nhan(the_ok, &font_td_26b, E_SO, 0, 128, 448);
  lv_obj_set_style_text_align(ok_td, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(ok_td, "Đã nhận tiền");
  l_ok_tien = nhan(the_ok, &font_tien_28b, E_XANH, 0, 178, 448);
  lv_obj_set_style_text_align(l_ok_tien, LV_TEXT_ALIGN_CENTER, 0);
  l_ok_ma = nhan(the_ok, &font_vn_14, E_MO, 0, 224, 448);
  lv_obj_set_style_text_align(l_ok_ma, LV_TEXT_ALIGN_CENTER, 0);

  // Đếm ngược + nút Đóng: góc dưới phải, dùng chung cho màn chờ CK và tiền mặt.
  l_dem = nhan(man, &font_vn_11, E_MO, COT_X, 250, COT_W);
  nut_dong = khoi(man, COT_X, 266, COT_W, 34, lv_color_white(), 17);
  lv_obj_add_flag(nut_dong, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(nut_dong, 8);
  lv_obj_set_style_bg_color(nut_dong, E_KE, LV_STATE_PRESSED);
  lv_obj_set_style_shadow_color(nut_dong, E_MUC, 0);
  lv_obj_set_style_shadow_width(nut_dong, 6, 0);
  lv_obj_set_style_shadow_offset_y(nut_dong, 1, 0);
  lv_obj_set_style_shadow_opa(nut_dong, 30, 0);
  lv_obj_add_event_cb(nut_dong, dong, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *l_dong = lv_label_create(nut_dong);
  lv_obj_set_style_text_font(l_dong, &font_vn_14, 0);
  lv_obj_set_style_text_color(l_dong, E_MUC, 0);
  lv_label_set_text(l_dong, "Đóng");
  lv_obj_center(l_dong);
}

// Vẽ mã mức H vào canvas I1 (1 bit/px), mỗi ô `s` px; chừa một hình vuông trắng ở giữa cho logo
// (cùng cách `utils/vietqr_logo.py` bên sidebot/matebot: ~24% bề ngang, số ô lẻ, 1 ô viền).
static bool ve_ma(const char *payload, bool logo) {
  static uint8_t ma[qrcodegen_BUFFER_LEN_FOR_VERSION(15)], tam[qrcodegen_BUFFER_LEN_FOR_VERSION(15)];
  if (!qrcodegen_encodeText(payload, tam, ma, qrcodegen_Ecc_HIGH, 1, 15, qrcodegen_Mask_AUTO, false))
    return false;
  int n = qrcodegen_getSize(ma);
  int s = QR_TOI_DA / n;
  if (s < 2) return false;
  int w = n * s;
  int o_l = logo ? (max(5, (int)lroundf(n * 0.24f)) | 1) : 0, goc = (n - o_l) / 2;

  lv_draw_buf_t *moi = lv_draw_buf_create(w, w, LV_COLOR_FORMAT_I1, LV_STRIDE_AUTO);
  if (!moi) return false;
  lv_canvas_set_draw_buf(cv, moi);
  if (buf_qr) lv_draw_buf_destroy(buf_qr);
  buf_qr = moi;
  lv_canvas_set_palette(cv, 0, lv_color_to_32(lv_color_white(), LV_OPA_COVER));
  lv_canvas_set_palette(cv, 1, lv_color_to_32(E_SO, LV_OPA_COVER));
  uint8_t *px = (uint8_t *)moi->data + 8;          // 8 byte đầu = bảng 2 màu
  uint32_t st = moi->header.stride;
  memset(px, 0, st * w);
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) {
      if (!qrcodegen_getModule(ma, x, y)) continue;
      if (o_l && x >= goc && x < goc + o_l && y >= goc && y < goc + o_l) continue;
      for (int py = y * s; py < (y + 1) * s; py++)
        for (int pxx = x * s; pxx < (x + 1) * s; pxx++) px[py * st + (pxx >> 3)] |= 0x80 >> (pxx & 7);
    }
  lv_image_cache_drop(moi);
  lv_obj_set_size(cv, w, w);
  lv_obj_set_pos(cv, (THE - w) / 2, (THE - w) / 2);
  lv_obj_invalidate(cv);

  if (o_l) {
    int vung = (o_l - 2) * s;                       // chữ 庭 lọt trong, chừa 1 ô viền
    lv_image_set_scale(im_logo, (uint32_t)(256 * vung / logo_qr.header.w));
    lv_obj_set_size(im_logo, logo_qr.header.w, logo_qr.header.h);
    lv_obj_align_to(im_logo, cv, LV_ALIGN_CENTER, 0, 0);
    lv_obj_remove_flag(im_logo, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(im_logo, LV_OBJ_FLAG_HIDDEN);
  }
  return true;
}

static void dat_dem(uint32_t con_ms) {
  uint32_t g = (con_ms + 999) / 1000;
  if (g == dem_cu) return;
  dem_cu = g;
  lv_label_set_text_fmt(l_dem, "Tự tắt sau %lu:%02lu", (unsigned long)(g / 60), (unsigned long)(g % 60));
}

static void hien(bool a, lv_obj_t *o) { if (a) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN); }

void mq_ve(const QrDon &d) {
  char s[32];
  tien(s, sizeof s, d.tong);
  bool ok = !strcmp(d.trang_thai, "da_nhan");
  bool tm = !ok && (d.tien_mat || !d.payload[0]);
  bool ck = !ok && !tm;
  hien(ck, the_qr); hien(ck, cot);
  hien(tm, the_tm);
  hien(ok, the_ok);
  hien(!ok, l_dem); hien(!ok, nut_dong);
  // Tiền mặt: đếm ngược + nút nằm giữa đáy thẻ trắng (nút xám nhạt cho nổi trên nền trắng);
  // chờ CK: góc dưới phải, dưới cột chữ.
  lv_obj_set_pos(nut_dong, tm ? (480 - COT_W) / 2 : COT_X, tm ? 244 : 266);
  lv_obj_set_style_bg_color(nut_dong, tm ? E_KE : lv_color_white(), 0);
  lv_obj_set_pos(l_dem, tm ? 0 : COT_X, tm ? 220 : 250);
  lv_obj_set_width(l_dem, tm ? 480 : COT_W);
  lv_obj_set_style_text_align(l_dem, tm ? LV_TEXT_ALIGN_CENTER : LV_TEXT_ALIGN_LEFT, 0);
  lv_obj_move_foreground(l_dem);
  lv_obj_move_foreground(nut_dong);
  if (ok) {
    lv_label_set_text(l_ok_tien, s);
    lv_label_set_text(l_ok_ma, d.ma);
  } else if (tm) {
    dat_tien(l_tm_tien, s, CO_TM, 2, 420);
    lv_label_set_text_fmt(l_tm_ma, "Đơn %s", d.ma);
  } else {
    if (strcmp(payload_hien, d.payload)) {
      if (!ve_ma(d.payload, d.logo)) lv_label_set_text(l_nhac, "Không vẽ được mã — dùng QR trên Discord / trang quầy");
      else lv_label_set_text(l_nhac, "Quét mã để chuyển khoản");
      strlcpy(payload_hien, d.payload, sizeof payload_hien);
    }
    dat_tien(l_tien, s, CO_CK, 3, COT_W);
    lv_label_set_text(l_ma, d.ma);
    lv_label_set_text(l_tk, d.tk);
    lv_label_set_text(l_chu_tk, d.chu_tk);
  }
  if (!ok) { dem_cu = UINT32_MAX; dat_dem((uint32_t)max(0, d.con_giay) * 1000); }
}

static void mo(const QrDon &d) {
  // App đang mở (Quỹ, Đèn…) tự đóng sau 2 phút không chạm và kéo màn chính lên — đè mất QR
  // khi khách đang quét. Đóng app trước; đóng màn QR xong luôn về màn chính.
  if (ma_dang_mo()) ma_dong();
  if (md_dang_mo()) md_dong();
  strlcpy(ma_hien, d.ma, sizeof ma_hien);
  tong_hien = d.tong;
  mq_ve(d);
  if (lv_screen_active() != man) lv_screen_load(man);
}

static void dong_man() {
  che_do = CD_KHONG;
  ma_hien[0] = 0;
  if (lv_screen_active() == man) gd_ve_man_chinh();
  lv_display_trigger_activity(nullptr);   // về màn chính không nhảy ngay sang màn chờ
}

static void dong(lv_event_t *) {
  strlcpy(ma_an, ma_hien, sizeof ma_an);
  dong_man();
}

bool mq_cap_nhat(const QrDon &d) {
  bool co = d.ma[0] && strcmp(d.trang_thai, "huy");
  if (!co) {
    if (che_do == CD_CHO) dong_man();
    return false;
  }
  if (!strcmp(d.trang_thai, "da_nhan")) {
    if (che_do != CD_CHO || strcmp(d.ma, ma_hien)) return false;
    che_do = CD_DA_NHAN;
    het_ok_ms = millis() + DA_NHAN_MS;
    mq_ve(d);
    return true;
  }
  if (!strcmp(d.ma, ma_an)) return false;              // đã bấm Đóng đơn này
  uint32_t han = millis() + (uint32_t)max(0, d.con_giay) * 1000;
  if (che_do == CD_CHO && !strcmp(d.ma, ma_hien)) {
    if ((int32_t)(han - han_ms) > 3000 || (int32_t)(han_ms - han) > 3000) han_ms = han;
    if (d.tong != tong_hien || strcmp(d.payload, payload_hien)) { tong_hien = d.tong; mq_ve(d); }   // đổi thanh toán
    return false;
  }
  if (cw_dang_mo()) return false;                       // đang chọn Wi-Fi: không chen ngang
  che_do = CD_CHO;
  han_ms = han;
  mo(d);
  return false;
}

void mq_chay() {
  if (che_do == CD_CHO) {
    int32_t con = (int32_t)(han_ms - millis());
    if (con <= 0) { dong_man(); return; }
    dat_dem((uint32_t)con);
  } else if (che_do == CD_DA_NHAN && (int32_t)(millis() - het_ok_ms) >= 0) {
    dong_man();
  }
}

bool mq_dang_mo() { return man && lv_screen_active() == man; }
