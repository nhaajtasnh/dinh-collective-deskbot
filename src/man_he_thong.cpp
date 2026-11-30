#include "man_he_thong.h"
#include <lvgl.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#ifdef ARDUINO
#include <Arduino.h>
#endif

LV_FONT_DECLARE(font_mono_14);
LV_FONT_DECLARE(font_mono_14b);
LV_FONT_DECLARE(font_mono_22b);
extern "C" const lv_image_dsc_t logo_dinh_dau, logo_dinh_chu;

static const int SO_DONG = 15;    // 320 px: thanh tiêu đề 26 + 15 dòng × 17 + chân
static const int RONG = 56;       // ký tự/dòng ở 14 px (≈8.4 px/ký tự trên 470 px)
static char dong[SO_DONG][RONG + 1];
static int so_dong = 0;           // tổng số dòng đã in (cuộn khi vượt SO_DONG)
static int dong_td = -1;          // dòng của thanh tiến độ
static lv_obj_t *man, *l_log, *l_chan;
static char buf[SO_DONG * (RONG + 1) + 1];

static void ve() {
  int dau = so_dong > SO_DONG ? so_dong - SO_DONG : 0;
  char *p = buf;
  for (int i = dau; i < so_dong; i++) {
    size_t n = strlen(dong[i % SO_DONG]);
    memcpy(p, dong[i % SO_DONG], n); p += n;
    if (i + 1 < so_dong) *p++ = '\n';
  }
  *p = 0;
  lv_label_set_text_static(l_log, buf);
  lv_refr_now(nullptr);
}

static void in_serial(const char *s, const char *dau = "[ota]") {
#ifdef ARDUINO
  Serial.printf("%s %s\n", dau, s);
#else
  (void)s; (void)dau;
#endif
}

static lv_obj_t *nhan(lv_obj_t *cha, const lv_font_t *f, uint32_t mau, int x, int y, int w) {
  lv_obj_t *l = lv_label_create(cha);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(mau), 0);
  lv_obj_set_style_text_line_space(l, 3, 0);
  lv_obj_set_pos(l, x, y);
  lv_obj_set_width(l, w);
  lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
  return l;
}

void term_mo(const char *phai) {
  so_dong = 0; dong_td = -1;
  if (!man) {
    man = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(man, lv_color_hex(0x000000), 0);
    lv_obj_set_style_pad_all(man, 0, 0);
    lv_obj_remove_flag(man, LV_OBJ_FLAG_SCROLLABLE);
    // Thanh tiêu đề đảo màu: nền trắng chữ đen.
    lv_obj_t *bar = lv_obj_create(man);
    lv_obj_set_size(bar, 480, 24);
    lv_obj_set_pos(bar, 0, 0);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_radius(bar, 0, 0);
    lv_obj_set_style_pad_all(bar, 0, 0);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *t = nhan(bar, &font_mono_14b, 0x000000, 8, 4, 300);
    lv_label_set_text(t, "DESKBOT // FIRMWARE UPDATE");
    lv_obj_t *r = nhan(bar, &font_mono_14b, 0x000000, 300, 4, 172);
    lv_obj_set_style_text_align(r, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_user_data(man, r);
    l_log = nhan(man, &font_mono_14, 0xFFFFFF, 8, 32, 464);
    l_chan = nhan(man, &font_mono_14, 0x7A7A7A, 8, 298, 464);
  }
  lv_label_set_text(static_cast<lv_obj_t *>(lv_obj_get_user_data(man)), phai);
  lv_label_set_text(l_chan, "");
  lv_label_set_text(l_log, "");
  lv_screen_load(man);
  lv_refr_now(nullptr);
}

static void dat(int i, const char *fmt, va_list ap) {
  vsnprintf(dong[i % SO_DONG], RONG + 1, fmt, ap);
}

int term_dong(const char *fmt, ...) {
  int i = so_dong++;
  va_list ap; va_start(ap, fmt); dat(i, fmt, ap); va_end(ap);
  in_serial(dong[i % SO_DONG]);
  ve();
  return i;
}

void term_sua(int i, const char *fmt, ...) {
  if (i < 0 || i >= so_dong || so_dong - i > SO_DONG) return;   // đã cuộn mất
  va_list ap; va_start(ap, fmt); dat(i, fmt, ap); va_end(ap);
  in_serial(dong[i % SO_DONG]);
  ve();
}

void term_ke() { term_dong("--------------------------------------------------------"); }

void term_tien_do(int da, int tong) {
  int pt = tong > 0 ? (int)((long long)da * 100 / tong) : 0;
  const int O = 26;
  char thanh[O + 1];
  int day = pt * O / 100;
  for (int k = 0; k < O; k++) thanh[k] = k < day ? '#' : '.';
  thanh[O] = 0;
  char s[RONG + 1];
  snprintf(s, sizeof s, "       [%s] %3d%% %4d/%dK", thanh, pt, da / 1024, tong / 1024);
  if (dong_td < 0) { dong_td = so_dong++; }
  strncpy(dong[dong_td % SO_DONG], s, RONG); dong[dong_td % SO_DONG][RONG] = 0;
  if (pt % 10 == 0) in_serial(s);
  ve();
}

void term_chan(const char *chu) {
  lv_label_set_text(l_chan, chu);
  lv_refr_now(nullptr);
}

// ── Splash ──────────────────────────────────────────────────────────────────
static lv_obj_t *anh(lv_obj_t *cha, const lv_image_dsc_t *src, uint32_t mau) {
  lv_obj_t *i = lv_image_create(cha);
  lv_image_set_src(i, src);
  lv_obj_set_style_image_recolor(i, lv_color_hex(mau), 0);   // ảnh A8: tô bằng màu này
  lv_obj_set_style_image_recolor_opa(i, LV_OPA_COVER, 0);
  return i;
}

void he_thong_khoi_dong(const char *phien_ban, const char *ra_ban) {
  lv_obj_t *m = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(m, lv_color_hex(0x000000), 0);
  lv_obj_set_style_pad_all(m, 0, 0);
  lv_obj_remove_flag(m, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *dau = anh(m, &logo_dinh_dau, 0xFFFFFF);
  lv_obj_align(dau, LV_ALIGN_TOP_MID, 0, 62);

  lv_obj_t *ten = nhan(m, &font_mono_22b, 0xFFFFFF, 0, 172, 480);
  lv_obj_set_style_text_align(ten, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(ten, "deskbot");

  // "by" + chữ "Dinh Collective Co, Ltd." (wordmark gốc của web), căn giữa cả cụm.
  lv_obj_t *by = nhan(m, &font_mono_14, 0x7A7A7A, 0, 0, 24);
  lv_label_set_text(by, "by");
  lv_obj_t *chu = anh(m, &logo_dinh_chu, 0xB4B4B4);
  int rong = 24 + 185;
  lv_obj_set_pos(by, (480 - rong) / 2, 207);
  lv_obj_set_pos(chu, (480 - rong) / 2 + 24, 208);

  char s[64];
  if (ra_ban && ra_ban[0]) snprintf(s, sizeof s, "v%s  build %s", phien_ban, ra_ban);
  else snprintf(s, sizeof s, "v%s  local build", phien_ban);
  lv_obj_t *pb = nhan(m, &font_mono_14, 0x5A5A5A, 0, 292, 480);
  lv_obj_set_style_text_align(pb, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(pb, s);

  lv_screen_load(m);
  lv_refr_now(nullptr);
  in_serial(s, "[khoi-dong] deskbot");
}
