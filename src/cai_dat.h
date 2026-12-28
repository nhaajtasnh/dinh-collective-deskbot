#pragma once
#include <Arduino.h>

struct CaiDat {
  String wifi_ten, wifi_mk, server, token;
  bool im_lang = false;     // tắt tiếng "ting"
  uint8_t do_sang = 80;
  uint8_t am_luong = 70;    // 0–100; 0 = im lặng (từ 2.0.3, thay nút loa)
  // Wi-Fi đã lưu (2.2.0), mới dùng gần nhất đứng đầu. wifi_ten/wifi_mk vẫn là mạng đang chọn
  // (khoá NVS "ssid"/"pass" giữ nguyên tên); danh sách ở khoá w0..w3 / k0..k3.
  String ds_ten[4], ds_mk[4];
  int n_wifi = 0;
  // Màn QR tại quầy (3.0.0): "studio" hoặc id trang DC_Events của hội chợ (khoá NVS "quay").
  // Bo chỉ hiện QR của đơn lập ở quầy này. Hội chợ hết ngày thì sidebot tự coi là Studio.
  String quay = "studio";
  // Tự in nhãn vận đơn (3.2.0): IP máy tem trong Wi-Fi Studio (khoá NVS "may_in"), trống = tắt.
  // Đặt ở deskbot.local/may-in. Đọc/ghi từ task khác qua may_in.h, không đọc thẳng.
  String may_in;
};
#define WIFI_TOI_DA 4

extern CaiDat cai_dat;
void cai_dat_doc();
void cai_dat_luu();
void cai_dat_xoa_wifi();
void cai_dat_wifi_them(const String &ten, const String &mk);   // thêm/đưa lên đầu + chọn làm mạng chính
void cai_dat_wifi_chon(int i);                                 // chọn mạng thứ i làm mạng chính
void cai_dat_wifi_xoa(int i);
bool cai_dat_du();
String cai_dat_bi_mat(const char *khoa, int dai, bool chi_so);  // sinh 1 lần, lưu NVS          // đủ Wi-Fi + token chưa

// Chế độ cài đặt: bo phát Wi-Fi riêng, mở trang 192.168.4.1 để nhập.
void cong_cai_dat_mo(String &ten_ap, String &mk_ap);
void cong_cai_dat_chay();   // gọi trong loop khi đang ở chế độ cài đặt
bool cong_cai_dat_xong();   // true khi người dùng đã bấm Lưu (sẽ khởi động lại)
