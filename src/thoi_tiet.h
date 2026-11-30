#pragma once
#include "man_cho.h"
// Thời tiết Hà Nội từ Open-Meteo (miễn phí, không cần khoá). HTTP thường, không TLS: dữ liệu
// công khai, và để khỏi tranh RAM TLS với phần hỏi tiền về. Task nền, 30 phút một lần.
void thoi_tiet_bat_dau();
bool thoi_tiet_lay(MCThoiTiet &out);   // true nếu có bản mới kể từ lần lấy trước
