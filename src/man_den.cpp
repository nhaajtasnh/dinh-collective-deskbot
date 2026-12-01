// Màn app Đèn (2.2.0) — xem man_den.h. Màn chỉ dựng lần đầu mở app (LVGL nằm PSRAM, 2.1.1).
#include "man_den.h"
#include "giao_dien.h"
#include <lvgl.h>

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

static const uint32_t TU_DONG_MS = 2UL * 60 * 1000;   // không chạm 2 phút: về màn chính
static const uint32_t KEO_MS = 400;                   // kéo thanh sáng: gửi tối đa ~2,5 lệnh/giây

// Ánh sáng trắng: tên + nhiệt độ màu (K). Đèn Yeelight trắng ấm/lạnh nhận 2700–6500.
static const char *CT_TEN[] = {"Ấm", "Dịu", "Tự nhiên", "Trắng"};
static const int CT_K[] = {2700, 3500, 4500, 6000};
static const int N_CT = 4;
// Màu (chỉ hiện khi đèn có set_rgb).
static const uint32_t MAU[] = {0xFF5A2E, 0xFFB000, 0x3FC46E, 0x2F7BFF, 0xB050FF};
static const int N_MAU = 5;

static lv_obj_t *man, *l_trang_thai, *nut_nguon, *cung, *gach, *l_bat, *l_phu;
static lv_obj_t *the_phai, *l_sang_so, *tr_sang, *l_mau_td, *o_ct[N_CT], *o_mau[N_MAU];
static lv_obj_t *phu_kin, *l_phu_kin, *nut_tim;
static DenTrangThai dt;
static bool dang_mo = false;
static uint32_t lan_keo = 0;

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

static void bong(lv_obj_t *o, int rong, int y, lv_opa_t opa) {
  lv_obj_set_style_shadow_color(o, E_MUC, 0);
  lv_obj_set_style_shadow_width(o, rong, 0);
  lv_obj_set_style_shadow_offset_y(o, y, 0);
  lv_obj_set_style_shadow_opa(o, opa, 0);
}

static bool san() { return dt.tinh == DEN_SAN; }

static void bam_ve(lv_event_t *) { md_dong(); }
static void bam_nguon(lv_event_t *) { if (san()) den_bat(!dt.bat); }
static void bam_tim(lv_event_t *) { den_tim_lai(); }
static void bam_ct(lv_event_t *e) { if (san()) den_ct(CT_K[(intptr_t)lv_event_get_user_data(e)]); }
static void bam_mau(lv_event_t *e) { if (san()) den_mau(MAU[(intptr_t)lv_event_get_user_data(e)]); }
static void keo_sang(lv_event_t *e) {
  int v = lv_slider_get_value(tr_sang);
  lv_label_set_text_fmt(l_sang_so, "%d%%", v);
  if (!san()) return;
  bool tha = lv_event_get_code(e) == LV_EVENT_RELEASED;
  if (tha || millis() - lan_keo > KEO_MS) { lan_keo = millis(); den_sang(v); }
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

static void tao() {
  man = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(man, E_NEN, 0);
  lv_obj_set_style_pad_all(man, 0, 0);
  lv_obj_remove_flag(man, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *ve = nhan(man, &font_vn_14, E_LINK, 16, 10);
  lv_label_set_text(ve, "‹ Màn chính");
  lv_obj_add_flag(ve, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(ve, 12);
  lv_obj_add_event_cb(ve, bam_ve, LV_EVENT_CLICKED, nullptr);
  lv_label_set_text(nhan(man, &font_td_26b, E_SO, 16, 30), "Đèn");
  l_trang_thai = nhan(man, &font_vn_11, E_MO, 164, 44, 300);
  lv_obj_set_style_text_align(l_trang_thai, LV_TEXT_ALIGN_RIGHT, 0);

  // ── Trái: nút nguồn lớn ──
  lv_obj_t *the = khoi(man, 16, 70, 208, 234, lv_color_white(), 14);
  bong(the, 16, 3, 30);
  nut_nguon = khoi(the, 44, 24, 120, 120, E_KE, 60);
  lv_obj_add_flag(nut_nguon, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_transform_scale(nut_nguon, 240, LV_STATE_PRESSED);
  lv_obj_set_style_transform_pivot_x(nut_nguon, 60, 0);
  lv_obj_set_style_transform_pivot_y(nut_nguon, 60, 0);
  lv_obj_add_event_cb(nut_nguon, bam_nguon, LV_EVENT_CLICKED, nullptr);
  // Biểu tượng nguồn: cung tròn hở trên + gạch đứng.
  cung = lv_arc_create(nut_nguon);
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
  l_bat = nhan(the, &font_vn_16b, E_SO, 8, 160, 192);
  lv_obj_set_style_text_align(l_bat, LV_TEXT_ALIGN_CENTER, 0);
  l_phu = nhan(the, &font_vn_11, E_MO, 8, 184, 192);
  lv_obj_set_style_text_align(l_phu, LV_TEXT_ALIGN_CENTER, 0);

  // ── Phải: độ sáng · ánh sáng trắng · màu ──
  the_phai = khoi(man, 236, 70, 228, 234, lv_color_white(), 14);
  bong(the_phai, 16, 3, 30);
  lv_label_set_text(nhan(the_phai, &font_vn_14, E_SO, 16, 14), "Độ sáng");
  l_sang_so = nhan(the_phai, &font_vn_12b, E_MO, 140, 15, 72);
  lv_obj_set_style_text_align(l_sang_so, LV_TEXT_ALIGN_RIGHT, 0);
  tr_sang = lv_slider_create(the_phai);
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

  khoi(the_phai, 16, 74, 196, 1, E_KE, 0);
  lv_label_set_text(nhan(the_phai, &font_vn_11, E_MO, 16, 82), "Ánh sáng trắng");
  for (int i = 0; i < N_CT; i++) {
    int x = 16 + i * 52;
    o_ct[i] = o_tron(the_phai, x + 5, 102, 38, mau_ct(CT_K[i]), bam_ct, i);
    lv_obj_t *l = nhan(the_phai, &font_vn_11, E_MUC, x - 2, 144, 52);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(l, CT_TEN[i]);
  }
  l_mau_td = nhan(the_phai, &font_vn_11, E_MO, 16, 168);
  lv_label_set_text(l_mau_td, "Màu");
  for (int i = 0; i < N_MAU; i++)
    o_mau[i] = o_tron(the_phai, 16 + i * 40, 188, 32, lv_color_hex(MAU[i]), bam_mau, i);

  // Chưa có đèn: phủ thẻ phải bằng lời nhắn + nút Tìm lại.
  phu_kin = khoi(the_phai, 0, 0, 228, 234, lv_color_white(), 14);
  lv_obj_add_flag(phu_kin, LV_OBJ_FLAG_CLICKABLE);
  l_phu_kin = nhan(phu_kin, &font_vn_14, E_SO, 16, 16, 196);
  lv_obj_set_height(l_phu_kin, LV_SIZE_CONTENT);
  lv_label_set_long_mode(l_phu_kin, LV_LABEL_LONG_WRAP);
  nut_tim = khoi(phu_kin, 16, 174, 196, 44, E_KE, 10);
  lv_obj_add_flag(nut_tim, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_color(nut_tim, lv_color_hex(0xE3E3E1), LV_STATE_PRESSED);
  lv_obj_add_event_cb(nut_tim, bam_tim, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *lt = lv_label_create(nut_tim);
  lv_obj_set_style_text_font(lt, &font_vn_16b, 0);
  lv_obj_set_style_text_color(lt, E_SO, 0);
  lv_label_set_text(lt, "Tìm lại đèn");
  lv_obj_center(lt);
}

static void an(lv_obj_t *o, bool a) {
  if (a) lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN); else lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
}

void md_ve(const DenTrangThai &t) {
  dt = t;
  bool ok = t.tinh == DEN_SAN;

  // Dòng góc phải: tên đèn + IP, hoặc lỗi đèn vừa báo.
  if (t.loi[0]) {
    lv_label_set_text(l_trang_thai, t.loi);
    lv_obj_set_style_text_color(l_trang_thai, E_CAM, 0);
  } else {
    if (t.ip[0]) lv_label_set_text_fmt(l_trang_thai, "%s · %s", t.ten[0] ? t.ten : "Yeelight", t.ip);
    else lv_label_set_text(l_trang_thai, "");
    lv_obj_set_style_text_color(l_trang_thai, E_MO, 0);
  }

  // Nút nguồn: bật = tô màu ánh đèn + quầng sáng; tắt / chưa nối = xám.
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
  // Đường viền nhạt khi tắt để nút không chìm vào thẻ trắng.
  lv_obj_set_style_border_width(nut_nguon, sang ? 0 : 1, 0);
  lv_obj_set_style_border_color(nut_nguon, lv_color_hex(0xE3E3E1), 0);

  if (!ok) {
    lv_label_set_text(l_bat, t.tinh == DEN_DANG_TIM ? "Đang tìm đèn" : t.tinh == DEN_DANG_NOI ? "Đang nối đèn"
                                                                  : "Chưa nối được");
    lv_label_set_text(l_phu, "");
  } else if (t.bat) {
    lv_label_set_text(l_bat, "Đang bật");
    if (t.che_do == 1) lv_label_set_text_fmt(l_phu, "Độ sáng %d%% · màu", t.sang);
    else lv_label_set_text_fmt(l_phu, "Độ sáng %d%% · %dK", t.sang, t.ct);
  } else {
    lv_label_set_text(l_bat, "Đang tắt");
    lv_label_set_text(l_phu, "Chạm để bật");
  }

  // Đang kéo thì không giật thanh về số cũ của đèn.
  if (!lv_obj_has_state(tr_sang, LV_STATE_PRESSED)) {
    lv_slider_set_value(tr_sang, t.sang > 0 ? t.sang : 1, LV_ANIM_OFF);
    lv_label_set_text_fmt(l_sang_so, "%d%%", t.sang > 0 ? t.sang : 1);
  }
  for (int i = 0; i < N_CT; i++) {
    int lech = t.ct - CT_K[i];
    chon(o_ct[i], ok && t.bat && t.che_do == 2 && lech > -300 && lech < 300);
    an(o_ct[i], !t.co_ct);
  }
  an(l_mau_td, !t.co_mau);
  for (int i = 0; i < N_MAU; i++) {
    an(o_mau[i], !t.co_mau);
    chon(o_mau[i], ok && t.bat && t.che_do == 1 && t.rgb == MAU[i]);
  }

  // Phủ thẻ phải khi chưa có đèn.
  an(phu_kin, ok);
  if (!ok) {
    char b[200];
    switch (t.tinh) {
      case DEN_DANG_TIM: snprintf(b, sizeof b, "Đang tìm đèn Yeelight trong mạng Wi-Fi…"); break;
      case DEN_DANG_NOI: snprintf(b, sizeof b, "Đang nối đèn ở %s…", t.ip); break;
      case DEN_KHONG_THAY:
        snprintf(b, sizeof b, "Không thấy đèn nào. Kiểm tra đèn đang có điện, đã bật LAN Control "
                              "trong app Yeelight, và cùng Wi-Fi với deskbot.");
        break;
      case DEN_MAT:
        if (t.ip[0]) snprintf(b, sizeof b, "Không nối được đèn ở %s. Đang thử lại; đèn còn điện và LAN Control còn bật không?", t.ip);
        else snprintf(b, sizeof b, "Mất Wi-Fi, đang thử lại.");
        break;
      default: snprintf(b, sizeof b, "Đang khởi động…"); break;
    }
    lv_label_set_text(l_phu_kin, b);
    an(nut_tim, t.tinh == DEN_DANG_TIM || t.tinh == DEN_CHUA);
  }
}

void md_mo() {
  if (!man) tao();
  dang_mo = true;
  den_mo(true);
  DenTrangThai t;
  if (!den_lay(t)) t = dt;
  md_ve(t);
  lv_screen_load(man);
}

bool md_dang_mo() { return dang_mo; }

void md_dong() {
  dang_mo = false;
  den_mo(false);
  gd_ve_man_chinh();
}

void md_chay() {
  if (!dang_mo) return;
  if (lv_display_get_inactive_time(nullptr) > TU_DONG_MS) { md_dong(); return; }
  DenTrangThai t;
  if (den_lay(t)) md_ve(t);
}
