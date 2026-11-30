#pragma once
// Màn "hệ thống" kiểu máy ảnh/synth: chỉ đen/trắng, Geist Mono bitmap (số 0 gạch chéo), tiếng Anh.
//  - he_thong_khoi_dong(): splash lúc cắm điện / khởi động lại (庭 DotGothic16 + deskbot by Dinh Collective).
//  - term_*: màn cập nhật firmware (từ 1.9.6).
void he_thong_khoi_dong(const char *phien_ban, const char *ra_ban);
// Màn cập nhật kiểu terminal (từ 1.9.6): nền đen, chữ trắng, tiếng Anh, in từng
// bước đang chạy (file nào đang tải, ô flash nào đang ghi) — tham khảo màn nạp firmware của
// Ricoh GR / OP-1. Mỗi dòng cũng in ra Serial. Chỉ dùng LVGL nên dựng được trên máy (host).
void term_mo(const char *tieu_de, const char *phai);  // mở màn: "DESKBOT // tieu_de" … phai
int  term_dong(const char *fmt, ...);              // thêm 1 dòng, trả về số thứ tự để sửa sau
void term_sua(int dong, const char *fmt, ...);     // viết đè 1 dòng đã in (vd "[ .. ]" → "[ ok ]")
void term_ke();                                    // dòng kẻ
void term_tien_do(int da, int tong);               // thanh [#####.....] + % + KB, dòng riêng
void term_chan(const char *chu);                   // dòng ở đáy màn
bool term_dang_mo();                               // màn terminal đang hiện?
bool term_da_cham();                               // có ai chạm màn terminal (đọc xong thì xoá)
