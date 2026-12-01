#include "man_cho.h"
#include <lvgl.h>
#include <stdio.h>

LV_FONT_DECLARE(font_so_lat);
LV_FONT_DECLARE(font_so_30);
LV_FONT_DECLARE(font_vn_12b);
LV_FONT_DECLARE(font_vn_11);
LV_FONT_DECLARE(font_vn_10b);
extern "C" const lv_image_dsc_t icon_tt_sun, icon_tt_cloudsun, icon_tt_cloud, icon_tt_rain, icon_tt_storm,
    icon_tt_fog, icon_tt_moon;
static const lv_image_dsc_t *ICON[] = {&icon_tt_sun, &icon_tt_cloudsun, &icon_tt_cloud, &icon_tt_rain,
                                       &icon_tt_storm, &icon_tt_fog, &icon_tt_moon};

// Màu ESSENSE Gray
#define NEN 0xDDDDDD
#define MUC 0x42423F
#define SO 0x222221
#define MO 0x7C7C78
#define TRANG 0xFFFFFF

static const int M = 16, G = 12;            // lề ngoài, khoảng cách chung
static const int HT = M + 6;                // đầu màn
static const int TW = (480 - 2 * M - G) / 2, TH = 186, TY = 51;   // thẻ lật
static const int BY = TY + TH + 6 + G, BH = 320 - M - BY;         // hàng cuối

static lv_obj_t *man, *l_duong, *l_am, *chip, *l_chip_so, *l_chip_ct, *l_so[2], *cham_chip;
static lv_obj_t *l_tt, *l_noi, *l_nhiet, *l_cao, *l_thap, *l_thu[7], *i_tt[7], *l_n7[7];
static volatile bool da_cham = false;
static void cham(lv_event_t *) { da_cham = true; }

static lv_obj_t *nhan(lv_obj_t *cha, const lv_font_t *f, uint32_t mau) {
  lv_obj_t *l = lv_label_create(cha);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(mau), 0);
  lv_label_set_text(l, "");
  return l;
}

static lv_obj_t *khoi(lv_obj_t *cha, int x, int y, int w, int h, int r, uint32_t mau, lv_opa_t opa) {
  lv_obj_t *o = lv_obj_create(cha);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_radius(o, r, 0);
  lv_obj_set_style_bg_color(o, lv_color_hex(mau), 0);
  lv_obj_set_style_bg_opa(o, opa, 0);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

static void bong(lv_obj_t *o, int rong, int y, lv_opa_t opa) {
  lv_obj_set_style_shadow_color(o, lv_color_hex(MUC), 0);
  lv_obj_set_style_shadow_width(o, rong, 0);
  lv_obj_set_style_shadow_offset_y(o, y, 0);
  lv_obj_set_style_shadow_opa(o, opa, 0);
}

// Một thẻ lật: 2 lớp sau mờ (lộ 3/6 px ở đáy) + thẻ trước, đường gập, gradient nhẹ, số.
static lv_obj_t *the_lat(int x) {
  lv_obj_t *l1 = khoi(man, x + 12, TY + 6, TW - 24, TH, 16, TRANG, 140); bong(l1, 6, 1, 30);
  lv_obj_t *l2 = khoi(man, x + 6, TY + 3, TW - 12, TH, 16, TRANG, 170); bong(l2, 6, 1, 30);
  (void)l1; (void)l2;
  lv_obj_t *t = khoi(man, x, TY, TW, TH, 16, TRANG, LV_OPA_COVER); bong(t, 12, 2, 42);
  lv_obj_set_style_clip_corner(t, true, 0);
  // gradient rất nhẹ hai bên đường gập
  lv_obj_t *g1 = khoi(t, 0, TH / 2 - 22, TW, 22, 0, TRANG, LV_OPA_COVER);
  lv_obj_set_style_bg_grad_color(g1, lv_color_hex(0xEFEFEF), 0);
  lv_obj_set_style_bg_grad_dir(g1, LV_GRAD_DIR_VER, 0);
  lv_obj_t *g2 = khoi(t, 0, TH / 2, TW, 22, 0, 0xF6F6F6, LV_OPA_COVER);
  lv_obj_set_style_bg_grad_color(g2, lv_color_hex(TRANG), 0);
  lv_obj_set_style_bg_grad_dir(g2, LV_GRAD_DIR_VER, 0);
  khoi(t, 0, TH / 2 - 1, TW, 1, 0, 0xE3E3E1, LV_OPA_COVER);
  lv_obj_t *l = nhan(t, &font_so_lat, SO);
  lv_obj_align(l, LV_ALIGN_CENTER, 0, 4);
  return l;
}

void mc_tao() {
  man = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(man, lv_color_hex(NEN), 0);
  lv_obj_set_style_pad_all(man, 0, 0);
  lv_obj_remove_flag(man, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(man, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(man, cham, LV_EVENT_CLICKED, nullptr);

  // Đầu màn
  l_duong = nhan(man, &font_vn_12b, MUC); lv_obj_set_pos(l_duong, M, HT - 10);
  l_am = nhan(man, &font_vn_11, MO);      lv_obj_set_pos(l_am, M, HT + 5);
  chip = khoi(man, 480 - M - 224, HT - 3, 224, 22, 11, TRANG, LV_OPA_COVER); bong(chip, 6, 1, 30);
  cham_chip = khoi(chip, 10, 9, 6, 6, 3, 0x34A853, LV_OPA_COVER);   // khớp tâm chữ số; xanh = vào, đỏ gạch = ra
  l_chip_so = nhan(chip, &font_vn_12b, SO);  lv_obj_align(l_chip_so, LV_ALIGN_LEFT_MID, 22, 0);
  l_chip_ct = nhan(chip, &font_vn_11, MO);
  lv_obj_set_size(l_chip_ct, 120, lv_font_get_line_height(&font_vn_11));   // 1 dòng, dài thì "…"
  lv_label_set_long_mode(l_chip_ct, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_align(l_chip_ct, LV_TEXT_ALIGN_RIGHT, 0);
  lv_obj_align(l_chip_ct, LV_ALIGN_RIGHT_MID, -10, 0);
  lv_obj_add_flag(chip, LV_OBJ_FLAG_HIDDEN);

  l_so[0] = the_lat(M);
  l_so[1] = the_lat(M + TW + G);

  // Hàng cuối: hiện tại (trái)
  int mid = BY + BH / 2, x = M;
  l_tt = nhan(man, &font_vn_12b, MUC); lv_obj_set_pos(l_tt, x, mid - 16);
  l_noi = nhan(man, &font_vn_10b, MUC); lv_obj_set_pos(l_noi, x, mid + 3);
  x += 72 + G;
  l_nhiet = nhan(man, &font_so_30, MUC); lv_obj_set_pos(l_nhiet, x, mid - 18);
  x += 48 + G - 4;
  l_cao = nhan(man, &font_vn_10b, MUC); lv_obj_set_pos(l_cao, x, mid - 15);
  l_thap = nhan(man, &font_vn_10b, MUC); lv_obj_set_pos(l_thap, x, mid + 1);
  x += 34 + G;
  khoi(man, x, BY + 4, 1, BH - 8, 0, 0xC4C4C2, LV_OPA_COVER);
  x += G;
  int cw = (480 - M - x) / 7;
  for (int i = 0; i < 7; i++) {
    int cx = x + cw * i;
    l_thu[i] = nhan(man, &font_vn_10b, MUC);
    lv_obj_set_width(l_thu[i], cw); lv_obj_set_style_text_align(l_thu[i], LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(l_thu[i], cx, BY);
    i_tt[i] = lv_image_create(man);
    lv_obj_set_style_image_recolor(i_tt[i], lv_color_hex(MUC), 0);
    lv_obj_set_style_image_recolor_opa(i_tt[i], LV_OPA_COVER, 0);
    lv_obj_set_pos(i_tt[i], cx + (cw - 20) / 2, mid - 9);
    l_n7[i] = nhan(man, &font_vn_10b, MUC);
    lv_obj_set_width(l_n7[i], cw); lv_obj_set_style_text_align(l_n7[i], LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(l_n7[i], cx, BY + BH - 13);
  }
  MCThoiTiet trong;
  mc_thoi_tiet(trong);
}

void mc_mo() { da_cham = false; lv_screen_load(man); }
bool mc_dang_mo() { return man && lv_screen_active() == man; }
bool mc_da_cham() { bool c = da_cham; da_cham = false; return c; }

void mc_gio(int gio, int phut, const char *duong, const char *am) {
  lv_label_set_text_fmt(l_so[0], "%02d", gio);
  lv_label_set_text_fmt(l_so[1], "%02d", phut);
  lv_label_set_text(l_duong, duong);
  lv_label_set_text(l_am, am);
}

void mc_thoi_tiet(const MCThoiTiet &t) {
  if (!t.co) {
    lv_label_set_text(l_tt, "Thời tiết");
    lv_label_set_text(l_noi, "đang tải…");
    lv_label_set_text(l_nhiet, "");
    lv_label_set_text(l_cao, ""); lv_label_set_text(l_thap, "");
    for (int i = 0; i < 7; i++) { lv_label_set_text(l_thu[i], ""); lv_label_set_text(l_n7[i], ""); lv_obj_add_flag(i_tt[i], LV_OBJ_FLAG_HIDDEN); }
    return;
  }
  lv_label_set_text(l_tt, t.trang_thai);
  lv_label_set_text_fmt(l_noi, "%s", t.noi);
  lv_label_set_text_fmt(l_nhiet, "%d°", t.nhiet);
  lv_label_set_text_fmt(l_cao, "↑ %d°", t.cao);
  lv_label_set_text_fmt(l_thap, "↓ %d°", t.thap);
  for (int i = 0; i < 7; i++) {
    lv_label_set_text(l_thu[i], t.thu[i] ? t.thu[i] : "");
    lv_label_set_text_fmt(l_n7[i], "%d°", t.nhiet7[i]);
    lv_image_set_src(i_tt[i], ICON[t.icon[i]]);
    lv_obj_remove_flag(i_tt[i], LV_OBJ_FLAG_HIDDEN);
  }
}

void mc_thoi_tiet_loi(const char *chu) {
  if (lv_label_get_text(l_nhiet)[0]) return;       // đã có dữ liệu cũ thì giữ
  lv_label_set_text(l_noi, chu);
}

void mc_tien(const char *so, const char *ct, bool ra) {
  if (!so || !so[0]) { lv_obj_add_flag(chip, LV_OBJ_FLAG_HIDDEN); return; }
  lv_obj_set_style_bg_color(cham_chip, lv_color_hex(ra ? 0xB5483B : 0x34A853), 0);
  lv_label_set_text(l_chip_so, so);
  lv_label_set_text(l_chip_ct, ct);
  lv_obj_remove_flag(chip, LV_OBJ_FLAG_HIDDEN);
}
