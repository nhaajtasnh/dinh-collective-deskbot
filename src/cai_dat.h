#pragma once
#include <Arduino.h>

struct CaiDat {
  String wifi_ten, wifi_mk, server, token;
  bool im_lang = false;     // tắt tiếng "ting"
  uint8_t do_sang = 80;
  uint8_t am_luong = 70;    // 0–100; 0 = im lặng (từ 2.0.3, thay nút loa)
};

extern CaiDat cai_dat;
void cai_dat_doc();
void cai_dat_luu();
void cai_dat_xoa_wifi();
bool cai_dat_du();
String cai_dat_bi_mat(const char *khoa, int dai, bool chi_so);  // sinh 1 lần, lưu NVS          // đủ Wi-Fi + token chưa

// Chế độ cài đặt: bo phát Wi-Fi riêng, mở trang 192.168.4.1 để nhập.
void cong_cai_dat_mo(String &ten_ap, String &mk_ap);
void cong_cai_dat_chay();   // gọi trong loop khi đang ở chế độ cài đặt
bool cong_cai_dat_xong();   // true khi người dùng đã bấm Lưu (sẽ khởi động lại)
