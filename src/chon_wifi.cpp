// Chọn Wi-Fi ngay trên màn (2.8.0) — xem chon_wifi.h. Chỉ đen/trắng, Geist Mono 1-bit, tiếng
// Anh như các màn hệ thống khác (man_he_thong.cpp). Font mono chỉ có ASCII: tên mạng có dấu
// hiện "?" ở chữ có dấu, vẫn chọn được (ten giữ nguyên byte gốc).
#include "chon_wifi.h"
#include <lvgl.h>
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(font_mono_14);
LV_FONT_DECLARE(font_mono_14b);

#define DEN   lv_color_hex(0x000000)
#define TRANG lv_color_hex(0xFFFFFF)
#define XAM   lv_color_hex(0x8A8A8A)

static const int TOI_DA = 16;
static MangWifi ds[TOI_DA];
static int n_ds = 0;

static lv_obj_t *man, *l_phai, *khung, *l_ly_do, *l_trang_thai;
static lv_obj_t *hang[TOI_DA], *l_hang[TOI_DA];
static lv_obj_t *nhom_ds, *nhom_mk, *l_ssid, *l_mk, *l_loi_mk, *ban_phim;
static bool mo = false;
static CwKetQua kq = CW_KHONG;
static int chon = -1;
static char mk[65];
static int n_mk = 0;
static int kieu_phim = 0;          // 0 thường, 1 HOA, 2 ký hiệu

static lv_obj_t *chu(lv_obj_t *cha, const lv_font_t *f, lv_color_t m, int x, int y, int w) {
  lv_obj_t *l = lv_label_create(cha);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, m, 0);
  lv_obj_set_pos(l, x, y);
  lv_obj_set_width(l, w);
  lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
  lv_label_set_text(l, "");
  return l;
}

static lv_obj_t *hop(lv_obj_t *cha, int x, int y, int w, int h) {
  lv_obj_t *o = lv_obj_create(cha);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_bg_color(o, DEN, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(o, 0, 0);
  lv_obj_set_style_radius(o, 0, 0);
  lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  return o;
}

// Nút chữ kiểu "[ rescan ]": viền trắng, nhấn thì đảo màu.
static lv_obj_t *nut(lv_obj_t *cha, const char *t, int x, int y, int w, lv_event_cb_t cb) {
  lv_obj_t *b = hop(cha, x, y, w, 30);
  lv_obj_set_style_border_color(b, TRANG, 0);
  lv_obj_set_style_border_width(b, 1, 0);
  lv_obj_set_style_bg_color(b, TRANG, LV_STATE_PRESSED);
  lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(b, 4);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *l = chu(b, &font_mono_14, TRANG, 0, 7, w);
  lv_obj_add_flag(l, LV_OBJ_FLAG_EVENT_BUBBLE);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(l, t);
  // Chữ đổi màu theo trạng thái nhấn của nút cha.
  lv_obj_add_event_cb(b, [](lv_event_t *e) {
    lv_obj_t *n = (lv_obj_t *)lv_event_get_target(e);
    lv_obj_t *c = lv_obj_get_child(n, 0);
    bool nhan = lv_event_get_code(e) == LV_EVENT_PRESSED;
    lv_obj_set_style_text_color(c, nhan ? DEN : TRANG, 0);
  }, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(b, [](lv_event_t *e) {
    lv_obj_set_style_text_color(lv_obj_get_child((lv_obj_t *)lv_event_get_target(e), 0), TRANG, 0);
  }, LV_EVENT_RELEASED, nullptr);
  lv_obj_add_event_cb(b, [](lv_event_t *e) {
    lv_obj_set_style_text_color(lv_obj_get_child((lv_obj_t *)lv_event_get_target(e), 0), TRANG, 0);
  }, LV_EVENT_PRESS_LOST, nullptr);
  return b;
}

// Tên mạng → ASCII cho font mono (byte ngoài ASCII thành '?', gộp chuỗi UTF-8 thành một '?').
static void ascii(const char *s, char *ra, int n) {
  int k = 0;
  for (const unsigned char *p = (const unsigned char *)s; *p && k < n - 1; p++) {
    if (*p < 0x80) ra[k++] = *p >= 0x20 ? *p : '?';
    else if ((*p & 0xC0) != 0x80) ra[k++] = '?';
  }
  ra[k] = 0;
}

static void ve_mk() {
  char a[40];
  ascii(ds[chon].ten, a, sizeof a);
  lv_label_set_text_fmt(l_ssid, "ssid   %s", a);
  lv_label_set_text_fmt(l_mk, "pass   %s_", mk);
}

// ── Bàn phím (buttonmatrix tự xử lý, chữ ASCII cho font mono) ──────────────────
static const char *PHIM[3][48] = {
  {"1","2","3","4","5","6","7","8","9","0","\n","q","w","e","r","t","y","u","i","o","p","\n",
   "a","s","d","f","g","h","j","k","l","\n","ABC","z","x","c","v","b","n","m","del","\n",
   "#+=","space",".","join",""},
  {"1","2","3","4","5","6","7","8","9","0","\n","Q","W","E","R","T","Y","U","I","O","P","\n",
   "A","S","D","F","G","H","J","K","L","\n","abc","Z","X","C","V","B","N","M","del","\n",
   "#+=","space",".","join",""},
  {"!","@","#","$","%","^","&","*","(",")","\n","-","_","=","+","[","]","{","}","\\","|","\n",
   ";",":","'","\"",",","<",">","/","?","\n","abc","~","`","!","?","-","_","@","del","\n",
   "abc","space",".","join",""},
};
// Độ rộng tương đối (1–15) + KHÔNG lặp phím khi giữ lâu (mặc định LVGL giữ > 0,4 s là lặp
// mỗi 0,1 s — chạm hơi lâu ra "00"); riêng "del" vẫn giữ để xoá liền.
#define R(n) ((lv_buttonmatrix_ctrl_t)((n) | LV_BUTTONMATRIX_CTRL_NO_REPEAT))
#define RX(n) ((lv_buttonmatrix_ctrl_t)(n))
static const lv_buttonmatrix_ctrl_t RONG_PHIM[] = {
  R(4),R(4),R(4),R(4),R(4),R(4),R(4),R(4),R(4),R(4),
  R(4),R(4),R(4),R(4),R(4),R(4),R(4),R(4),R(4),R(4),
  R(4),R(4),R(4),R(4),R(4),R(4),R(4),R(4),R(4),
  R(6),R(4),R(4),R(4),R(4),R(4),R(4),R(4),RX(6),
  R(5),R(12),R(3),R(6),
};

static void dat_kieu(int k) {
  kieu_phim = k;
  lv_buttonmatrix_set_map(ban_phim, PHIM[k]);
  lv_buttonmatrix_set_ctrl_map(ban_phim, RONG_PHIM);
}

static void bam_phim(lv_event_t *) {
  uint32_t i = lv_buttonmatrix_get_selected_button(ban_phim);
  if (i == LV_BUTTONMATRIX_BUTTON_NONE) return;
  const char *t = lv_buttonmatrix_get_button_text(ban_phim, i);
  if (!t) return;
  if (!strcmp(t, "del")) { if (n_mk) mk[--n_mk] = 0; }
  else if (!strcmp(t, "ABC")) { dat_kieu(1); return; }
  else if (!strcmp(t, "abc")) { dat_kieu(0); return; }
  else if (!strcmp(t, "#+=")) { dat_kieu(2); return; }
  else if (!strcmp(t, "join")) { if (n_mk >= 8) kq = CW_CHON; else lv_label_set_text(l_loi_mk, "password needs 8+ characters"); return; }
  else if (n_mk < 63) {
    char c = !strcmp(t, "space") ? ' ' : t[0];
    mk[n_mk++] = c;
    mk[n_mk] = 0;
  }
  lv_label_set_text(l_loi_mk, "");
  ve_mk();
}

// ── Sự kiện ──────────────────────────────────────────────────────────────────
static void bam_hang(lv_event_t *e) {
  int i = (intptr_t)lv_event_get_user_data(e);
  if (i >= n_ds) return;
  chon = i;
  mk[0] = 0;
  n_mk = 0;
  if (ds[i].da_luu || ds[i].mo) { kq = CW_CHON; return; }
  lv_obj_add_flag(nhom_ds, LV_OBJ_FLAG_HIDDEN);
  lv_obj_remove_flag(nhom_mk, LV_OBJ_FLAG_HIDDEN);
  dat_kieu(0);
  lv_label_set_text(l_loi_mk, "");
  ve_mk();
  lv_label_set_text(l_phai, "PASSWORD");
}
static void bam_do_lai(lv_event_t *) { kq = CW_DO_LAI; }
static void bam_qr(lv_event_t *) { kq = CW_QR; }
static void bam_huy(lv_event_t *) { kq = CW_HUY; }
static void bam_ve_ds(lv_event_t *) {
  lv_obj_add_flag(nhom_mk, LV_OBJ_FLAG_HIDDEN);
  lv_obj_remove_flag(nhom_ds, LV_OBJ_FLAG_HIDDEN);
  lv_label_set_text_fmt(l_phai, "%d FOUND", n_ds);
  chon = -1;
}

// ── Dựng màn ─────────────────────────────────────────────────────────────────
static const int HH = 30;          // cao một dòng mạng

static void tao() {
  man = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(man, DEN, 0);
  lv_obj_set_style_pad_all(man, 0, 0);
  lv_obj_remove_flag(man, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *bar = hop(man, 0, 0, 480, 24);                 // thanh tiêu đề đảo màu
  lv_obj_set_style_bg_color(bar, TRANG, 0);
  lv_label_set_text(chu(bar, &font_mono_14b, DEN, 8, 4, 300), "DESKBOT // WI-FI");
  l_phai = chu(bar, &font_mono_14b, DEN, 300, 4, 172);
  lv_obj_set_style_text_align(l_phai, LV_TEXT_ALIGN_RIGHT, 0);

  // ── Danh sách mạng ──
  nhom_ds = hop(man, 0, 24, 480, 296);
  l_ly_do = chu(nhom_ds, &font_mono_14, XAM, 8, 6, 464);
  khung = hop(nhom_ds, 0, 26, 480, 200);
  lv_obj_add_flag(khung, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(khung, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(khung, LV_SCROLLBAR_MODE_ACTIVE);
  for (int i = 0; i < TOI_DA; i++) {
    lv_obj_t *h = hop(khung, 0, i * HH, 480, HH);
    lv_obj_add_flag(h, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(h, TRANG, LV_STATE_PRESSED);
    lv_obj_add_event_cb(h, bam_hang, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)i);
    l_hang[i] = chu(h, &font_mono_14, TRANG, 8, 7, 464);
    lv_obj_set_style_text_color(l_hang[i], DEN, LV_STATE_PRESSED);
    lv_obj_add_flag(l_hang[i], LV_OBJ_FLAG_EVENT_BUBBLE);
    hang[i] = h;
  }
  l_trang_thai = chu(nhom_ds, &font_mono_14, TRANG, 8, 230, 464);
  nut(nhom_ds, "[ rescan ]", 8, 258, 140, bam_do_lai);
  nut(nhom_ds, "[ qr setup ]", 170, 258, 140, bam_qr);
  nut(nhom_ds, "[ cancel ]", 332, 258, 140, bam_huy);

  // ── Gõ mật khẩu ──
  nhom_mk = hop(man, 0, 24, 480, 296);
  lv_obj_add_flag(nhom_mk, LV_OBJ_FLAG_HIDDEN);
  lv_obj_t *ve = chu(nhom_mk, &font_mono_14, TRANG, 8, 6, 120);
  lv_label_set_text(ve, "< networks");
  lv_obj_add_flag(ve, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(ve, 10);
  lv_obj_add_event_cb(ve, bam_ve_ds, LV_EVENT_CLICKED, nullptr);
  l_ssid = chu(nhom_mk, &font_mono_14, TRANG, 8, 30, 464);
  l_mk = chu(nhom_mk, &font_mono_14b, TRANG, 8, 50, 464);
  l_loi_mk = chu(nhom_mk, &font_mono_14, XAM, 8, 72, 464);
  ban_phim = lv_buttonmatrix_create(nhom_mk);
  lv_obj_set_pos(ban_phim, 0, 96);
  lv_obj_set_size(ban_phim, 480, 200);
  lv_obj_set_style_bg_color(ban_phim, DEN, 0);
  lv_obj_set_style_border_width(ban_phim, 0, 0);
  lv_obj_set_style_radius(ban_phim, 0, 0);
  lv_obj_set_style_pad_all(ban_phim, 4, 0);
  lv_obj_set_style_pad_gap(ban_phim, 4, 0);
  lv_obj_set_style_bg_color(ban_phim, DEN, LV_PART_ITEMS);
  lv_obj_set_style_bg_color(ban_phim, TRANG, LV_PART_ITEMS | LV_STATE_PRESSED);
  lv_obj_set_style_text_color(ban_phim, TRANG, LV_PART_ITEMS);
  lv_obj_set_style_text_color(ban_phim, DEN, LV_PART_ITEMS | LV_STATE_PRESSED);
  lv_obj_set_style_text_font(ban_phim, &font_mono_14, LV_PART_ITEMS);
  lv_obj_set_style_border_color(ban_phim, TRANG, LV_PART_ITEMS);
  lv_obj_set_style_border_width(ban_phim, 1, LV_PART_ITEMS);
  lv_obj_set_style_radius(ban_phim, 0, LV_PART_ITEMS);
  lv_obj_set_style_shadow_width(ban_phim, 0, LV_PART_ITEMS);
  lv_obj_add_event_cb(ban_phim, bam_phim, LV_EVENT_VALUE_CHANGED, nullptr);
  dat_kieu(0);
}

void cw_mo(const char *ly_do) {
  if (!man) tao();
  n_ds = 0;
  kq = CW_KHONG;
  chon = -1;
  bam_ve_ds(nullptr);
  for (int i = 0; i < TOI_DA; i++) lv_obj_add_flag(hang[i], LV_OBJ_FLAG_HIDDEN);
  lv_label_set_text(l_ly_do, ly_do ? ly_do : "");
  lv_label_set_text(l_phai, "SCANNING");
  lv_label_set_text(l_trang_thai, "[ |  ] scan");
  mo = true;
  lv_screen_load(man);
}

void cw_dat_ds(const MangWifi *moi, int n) {
  if (!man) return;
  if (n < 0) {
    n_ds = 0;
    lv_label_set_text(l_phai, "SCAN FAILED");
    lv_label_set_text(l_trang_thai, "[fail] scan. tap rescan.");
    return;
  }
  n_ds = n > TOI_DA ? TOI_DA : n;
  for (int i = 0; i < n_ds; i++) ds[i] = moi[i];
  lv_label_set_text_fmt(l_phai, "%d FOUND", n_ds);
  lv_label_set_text(l_trang_thai, n_ds ? "" : "no 2.4GHz network found. tap rescan.");
  for (int i = 0; i < TOI_DA; i++) {
    if (i >= n_ds) { lv_obj_add_flag(hang[i], LV_OBJ_FLAG_HIDDEN); continue; }
    lv_obj_remove_flag(hang[i], LV_OBJ_FLAG_HIDDEN);
    char a[40];
    ascii(ds[i].ten, a, 31);
    // "> Ten mang ..........  -52 dBm  saved"
    lv_label_set_text_fmt(l_hang[i], "%c %-30s %4d dBm  %s", ds[i].da_luu ? '*' : ' ', a, ds[i].rssi,
                          ds[i].da_luu ? "saved" : ds[i].mo ? "open " : "");
  }
  lv_obj_scroll_to_y(khung, 0, LV_ANIM_OFF);
}

bool cw_dang_mo() { return mo; }
void cw_dong() { mo = false; }

CwKetQua cw_ket_qua(char *ten, int n_ten, char *mk_ra, int n_mk_ra, bool *da_luu) {
  CwKetQua k = kq;
  kq = CW_KHONG;
  if (k == CW_CHON && chon >= 0) {
    snprintf(ten, n_ten, "%s", ds[chon].ten);
    snprintf(mk_ra, n_mk_ra, "%s", mk);
    if (da_luu) *da_luu = ds[chon].da_luu;
    lv_label_set_text(l_trang_thai, "");
  }
  if (k == CW_DO_LAI) {
    lv_label_set_text(l_phai, "SCANNING");
    lv_label_set_text(l_trang_thai, "[ |  ] scan");
  }
  return k;
}
