#pragma once
#include "tien_ve.h"

void gd_tao();                                   // sau khi LVGL + màn sẵn sàng
void gd_dang_ket_noi(const String &wifi);        // màn chờ vào Wi-Fi
void gd_cai_dat(const String &ten_ap, const String &mk_ap, const char *ly_do);
void gd_cap_nhat(const TrangThai &tt, int moi_idx);  // moi_idx >= 0: nháy khoản mới
void gd_trang_thai_mang(bool ok, const char *chu);
void gd_bao_loi_cho(const char *chu);              // lỗi khi chưa lấy được lần nào
void gd_dat_chan(const char *chu);              // dòng chẩn đoán nhạt cạnh tag "x lượt"
void gd_tick();
void gd_toast(const char *chu, uint32_t ms = 2000);   // dải chữ nhỏ dưới màn chính (3.2.0 công khai)                                  // gọi trong loop: tắt nháy, v.v.
// Bảng thông tin (chạm vào màn để mở).
struct ThongTin { String ip, wifi, server, codec, cam_ung, chup, chup_ngan, chup_ma, cap_nhat; int rssi; };
// Màn chờ dùng cho lúc đang cập nhật (vẽ ngay, không đợi vòng lặp).
void gd_bao_cap_nhat(const char *tieu_de, const char *chu);
void gd_tien_do_cap_nhat(int phan_tram);
// Thanh độ sáng trên bảng Thông tin gọi ham(phần trăm, luu) — luu = true khi thả tay.
void gd_dat_ham_do_sang(void (*ham)(int phan_tram, bool luu), int hien_tai);   // 0–100, thanh dưới màn chờ
void gd_dat_thong_tin(const ThongTin &tt);
// Sự kiện từ giao diện → main xử lý.
enum SuKien { SK_KHONG, SK_DOI_TIENG, SK_XOAY, SK_CAI_LAI_WIFI, SK_CAP_NHAT, SK_MAN_CHO, SK_HUY_CAI, SK_CHON_WIFI, SK_XOA_WIFI, SK_CHON_QUAY };
SuKien gd_su_kien();
// Cài đặt › Wi-Fi (2.2.0): danh sách mạng đã lưu, [0] = đang dùng. SK_CHON_WIFI / SK_XOA_WIFI
// kèm số thứ tự mạng, đọc bằng gd_wifi_so().
void gd_dat_ds_wifi(const String *ten, int n);
int gd_wifi_so();
// Cài đặt › Quầy (3.0.0): danh sách quầy sidebot gửi trong tiền về; SK_CHON_QUAY kèm số thứ tự.
void gd_dat_quay(const TrangThai &tt);
int gd_quay_so();
bool gd_o_man_chinh();                          // màn chính đang hiện, không mở bảng nào
void gd_ve_man_chinh();
void gd_mo_cd();
void gd_dat_ham_am_luong(void (*ham)(int phan_tram, bool luu), int hien_tai);   // 0 = tắt tiếng
void gd_dat_wifi(int rssi, bool ket_noi);        // biểu tượng Wi-Fi góc phải                                 // mở Cài đặt
void gd_dat_im_lang(bool im);
