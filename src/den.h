#pragma once
// Đèn Yeelight qua LAN (2.2.0, nhiều đèn + phòng từ 2.3.0). Giao thức Yeelight "LAN Control":
// JSON một dòng qua TCP cổng 55443, không token, không cloud — phải bật LAN Control trong app
// Yeelight, và deskbot phải CÙNG mạng Wi-Fi với đèn. Bo tự dò đèn bằng SSDP (multicast
// 239.255.255.250:1982). Tên đèn + phòng đặt ở trang http://deskbot.local/den (chup_man.cpp),
// lưu NVS ngăn "manhinh": "den_ds" (mỗi dòng: id, ip, phòng, có màu, có ct, tên) và
// "den_phong" (mỗi dòng một phòng, theo thứ tự hiện).
// Task mạng riêng (CPU1), chỉ dựng lần đầu cần; giữ kết nối khi app Đèn mở (hoặc trang web
// vừa mở) để nhận "props" đèn tự báo, còn lại thì ngắt.
#include <Arduino.h>

#define DEN_TOI_DA   12
#define PHONG_TOI_DA 8

enum DenTinh { DEN_CHUA, DEN_DANG_TIM, DEN_KHONG_THAY, DEN_SAN, DEN_MAT };

struct Den {
  char id[20], ip[16], ten[32], model[16];
  int8_t phong;            // chỉ số trong DsDen::phong; -1 = chưa xếp phòng
  bool noi;                // đang có kết nối TCP
  bool bat;
  int sang;                // 1–100
  int ct;                  // K
  uint32_t rgb;
  int che_do;              // color_mode Yeelight: 1 màu RGB, 2 nhiệt độ màu, 3 HSV
  bool co_mau, co_ct;      // đèn có set_rgb / set_ct_abx
};

struct DsDen {
  DenTinh tinh;
  bool dang_quet;
  int n;
  Den d[DEN_TOI_DA];
  int n_phong;
  char phong[PHONG_TOI_DA][28];
  char loi[64];            // lỗi đèn trả về gần nhất
  uint32_t phien;          // tăng khi danh sách đèn / tên / phòng đổi → màn dựng lại ô
};

void den_mo(bool mo);              // app Đèn mở/đóng
void den_giu();                    // trang web /den vừa mở: giữ task chạy 3 phút
void den_bat(int i, bool bat);
void den_bat_phong(int p, bool bat);   // p = -1: đèn chưa xếp phòng
void den_sang(int i, int phan_tram);   // đang tắt thì bật lên luôn
void den_ct(int i, int kelvin);
void den_mau(int i, uint32_t rgb);
void den_nhay(int i);              // nháy vài lần để biết đèn nào là đèn nào
void den_tim_lai();
bool den_lay(DsDen &out);          // true = có thay đổi từ lần lấy trước (chép vào out)
void den_doc(DsDen &out);          // luôn chép
// Trang web: đặt danh sách phòng (mỗi dòng một phòng), rồi tên + phòng từng đèn theo id.
void den_dat_phong(const String &ds_phong);
void den_dat_den(const char *id, const String &ten, int phong);
void den_luu();
int den_tim_id(const char *id);    // chỉ số đèn theo id, -1 nếu không có
// 3.1.0: đèn dò không ra (SSDP rơi gói) thì thêm tay theo IP; xoá đèn khỏi danh sách.
bool den_them_ip(const char *ip);  // false = IP sai hoặc đã có
void den_xoa(const char *id);      // làm ở lượt task kế tiếp
