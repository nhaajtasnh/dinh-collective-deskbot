#pragma once
// Màn app Quỹ / Đơn hàng / Hoá đơn (2.1.0): MỘT màn danh sách chung (ô số liệu + danh sách
// cuộn) vẽ từ JSON sidebot, và màn khoá mã 4 số cho Quỹ. Bố cục ESSENSE Gray như Cài đặt:
// lề 16, khoảng cách 12, "‹ Màn chính" + tiêu đề 26 px.
#include "app_du_lieu.h"

void ma_tao();
// ten = đường dẫn app bên sidebot ("quy", "don-hang", "hoa-don"); can_pin = mở màn khoá trước.
void ma_mo(const char *ten, const char *tieu_de, bool can_pin);
// Mã đúng được nhớ 2 phút kể từ lần dùng cuối (2.4.0): mở Quỹ rồi chạm xem vài khoản không phải
// nhập lại. Sai mã / hết 2 phút thì quên.
bool ma_dang_mo();
void ma_dong();          // về màn chính, quên mã
void ma_chay();          // gọi trong loop: hỏi lại định kỳ, nhận kết quả, tự đóng khi để lâu
// Vẽ kết quả (main gọi qua ma_chay; tách ra để dựng ảnh xem trước trên máy).
void ma_ve(const KetQuaApp &kq);
void ma_ve_khoa(const char *trang_thai, int mau, int so_cham);   // mau: 0 xám, 1 đỏ, 2 cam
