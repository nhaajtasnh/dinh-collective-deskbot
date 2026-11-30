#pragma once
#include "man_cho.h"
// Thời tiết Hà Nội từ Open-Meteo (miễn phí, không cần khoá). HTTP thường, không TLS: dữ liệu
// công khai, và để khỏi tranh RAM TLS với phần hỏi tiền về. Task nền, 30 phút một lần.
void thoi_tiet_bat_dau();
bool thoi_tiet_lay(MCThoiTiet &out);   // true nếu có bản mới kể từ lần lấy trước
int thoi_tiet_loi();                   // 0 ổn; >0 mã HTTP; -1 không mở được; -2 JSON; -9 chưa có Wi-Fi
