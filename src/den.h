#pragma once
// Đèn Yeelight qua LAN (2.2.0). Giao thức Yeelight "LAN Control": JSON một dòng qua TCP cổng
// 55443, không token, không qua cloud — phải bật LAN Control trong app Yeelight. Bo tự dò đèn
// bằng SSDP (multicast 239.255.255.250:1982), nên không cần nhập IP; IP lần trước lưu NVS
// (ngăn "manhinh", khoá "den_ip") để dò hỏng vẫn thử được.
// Task mạng riêng (CPU1), chỉ dựng lần đầu mở app Đèn; giữ kết nối khi app mở để nhận "props"
// đèn tự báo khi ai đó đổi bằng điện thoại, đóng app là ngắt.
#include <Arduino.h>

enum DenTinh { DEN_CHUA, DEN_DANG_TIM, DEN_KHONG_THAY, DEN_DANG_NOI, DEN_SAN, DEN_MAT };

struct DenTrangThai {
  DenTinh tinh = DEN_CHUA;
  bool bat = false;
  int sang = 0;            // 1–100
  int ct = 4000;           // K
  uint32_t rgb = 0xFFFFFF;
  int che_do = 2;          // color_mode Yeelight: 1 màu RGB, 2 nhiệt độ màu, 3 HSV
  bool co_mau = false;     // đèn có set_rgb
  bool co_ct = true;       // đèn có set_ct_abx
  char ip[16] = "";
  char ten[32] = "";       // tên đặt trong app Yeelight (nếu có)
  char model[16] = "";
  char loi[48] = "";       // lỗi đèn trả về gần nhất (vd. hết lượt lệnh)
};

void den_mo(bool mo);              // app Đèn mở/đóng: mở thì giữ kết nối, đóng thì ngắt
void den_bat(bool bat);
void den_sang(int phan_tram);      // 1–100; đang tắt thì bật lên luôn
void den_ct(int kelvin);           // 2700–6500
void den_mau(uint32_t rgb);
void den_tim_lai();                // quên IP, dò lại
bool den_lay(DenTrangThai &out);   // true = có thay đổi từ lần lấy trước
