#pragma once
// Dữ liệu các app Quỹ / Đơn hàng / Hoá đơn / Kho (2.1.0, Kho từ 2.1.2). Sidebot `GET /man-hinh/app/<ten>` trả một
// dạng JSON chung đã định dạng sẵn (số tiền, giờ VN); bo chỉ vẽ — xem utils/man_hinh_app.py
// bên sidebot. Hỏi bằng CHÍNH task + kết nối TLS của tiền về (tien_ve.cpp): hai phiên TLS cùng
// lúc dễ hết RAM trong (Mbed TLS). Mảng char cố định, struct nằm trong PSRAM: không cấp phát
// chuỗi nhỏ trên RAM trong.
#include <Arduino.h>

#define APP_O    4
#define APP_DONG 30   // Quỹ: số dư từng quỹ + giao dịch gần đây (2.1.2)

struct AppO { char nhan[32], gia_tri[32], mau[6]; };
struct AppDong {
  char chinh[96], phu[128], so[28], tag[40], mau[6];
  bool muc;                 // dòng tiêu đề mục
  // Màn chi tiết khoản (kieu "chi_tiet", 2.7.0): phai = cột phải 1/3; dai = xuống dòng (nội dung CK);
  // day = ghim đáy cột trái (dòng sổ); dam = chữ đậm lớn (người nhận/gửi). `phu` là nhãn, `chinh` là giá trị.
  bool phai, dai, day, dam;
};

struct KetQuaApp {
  char ten[40];        // "quy"… hoặc "gd-<id Casso>" (chi tiết một khoản, 2.4.0)
  int ma;              // 200 = có số; 401 token; 403 sai mã; 429 khoá; 503 server chưa bật; <0 mạng
  int con, khoa_giay;  // 403: còn sai được mấy lần; 429: còn khoá mấy giây
  bool dang_tinh;      // server chưa có số, hỏi lại sau vài giây
  char tieu_de[32], cap_nhat[8], trong[64], loi[96];
  char kieu[12];       // "" = danh sách; "chi_tiet" = màn chi tiết một khoản (2.7.0)
  int n_o, n_dong;
  AppO o[APP_O];
  AppDong dong[APP_DONG];
};

// Xếp một lượt hỏi app `ten` (pin rỗng nếu app không cần); task mạng chạy ngay.
void app_hoi(const char *ten, const char *pin);
// Có kết quả mới thì chép vào *out và trả true.
bool app_lay(KetQuaApp *out);
