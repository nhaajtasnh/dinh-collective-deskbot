#pragma once
// Màn QR thanh toán tại quầy (3.0.0, 04/12/2026). Lập đơn ở /quay (web) hoặc /order (Discord)
// xong, sidebot giữ "đơn đang chờ" của từng quầy (Studio hoặc hội chợ đang mở) và gửi kèm
// trong `/man-hinh/tien-ve?quay=<id>`; bo quay mặt về phía khách, tự bật màn này:
//   - chờ chuyển khoản: QR VietQR (bo tự vẽ từ payload, mức sửa lỗi H, logo 庭 giữa mã khi là
//     tài khoản công ty) + số tiền + mã đơn + tài khoản nhận;
//   - tiền mặt: chỉ số tiền thật to cho khách nhìn;
//   - đã nhận: dấu ✓ xanh + số tiền, 6 giây rồi tự về.
// Đơn huỷ / quá hạn / sidebot thôi gửi thì tự tắt. Nút "Đóng" tắt tay (đơn đó không bật lại).
// Bo không giữ token ngân hàng: payload do sidebot dựng sẵn.
#include <stdint.h>

struct QrDon {
  char ma[20];             // "DH261204-03"; rỗng = không có đơn chờ
  int64_t tong;
  char payload[320];       // chuỗi VietQR (EMVCo); rỗng với đơn tiền mặt
  char tk[64];             // "MB Bank · 11235813"
  char chu_tk[64];         // "DINH COLLECTIVE CO.LTD"
  char trang_thai[12];     // "cho" | "da_nhan" | "huy"
  bool logo;               // tài khoản công ty → logo 庭 giữa mã (quy tắc 17/10)
  bool tien_mat;
  int con_giay;            // còn bao lâu thì tự tắt (sidebot tính)
};

void mq_tao();
// Gọi mỗi lần có dữ liệu mới từ sidebot (kể cả khi không có đơn: d.ma rỗng).
// Trả true nếu vừa chuyển sang "đã nhận" (để main kêu ting nếu Casso chưa kêu).
bool mq_cap_nhat(const QrDon &d);
void mq_chay();          // gọi trong loop: đếm ngược, tự đóng màn "đã nhận"
bool mq_dang_mo();
// Vẽ thẳng một trạng thái (dựng ảnh xem trước trên máy).
void mq_ve(const QrDon &d);
