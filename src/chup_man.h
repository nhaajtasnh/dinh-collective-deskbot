#pragma once
#include <Arduino.h>
// Chụp màn qua Wi-Fi (từ 1.3): mở http://dinh-man-hinh.local trên máy cùng mạng, nhập mã
// 4 số ghi ở bảng Thông tin → thấy ảnh màn hiện tại, có nút tải PNG. Mã sinh ngẫu nhiên
// một lần, lưu trong bo (1.4); sai 5 lần liền khoá 1 phút.
void chup_man_bat();          // gọi khi đã vào Wi-Fi (không phải chế độ cài đặt)
void chup_man_tat();          // trước khi mở cài đặt (trang cài đặt cũng dùng cổng 80)
void chup_man_chay();         // gọi trong loop, CÙNG luồng với lv_timer_handler
String chup_man_link();       // "http://dinh-man-hinh.local/?k=…" (cho mã QR)
String chup_man_ma();         // mã 4 số
