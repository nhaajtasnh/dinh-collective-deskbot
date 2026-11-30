#pragma once
#include <stdint.h>

// Gọi `xong` (trong ngắt) mỗi lần một mảng điểm ảnh gửi xong ra màn.
bool lcd_bat_dau(void (*xong)());
// Vẽ hình chữ nhật [x1..x2] × [y1..y2] (gồm cả hai đầu) theo toạ độ GỐC của tấm
// màn (dọc 320×480). `px` là RGB565 đã đảo byte (big-endian).
void lcd_ve(int x1, int y1, int x2, int y2, const void *px);
void lcd_do_sang(uint8_t phan_tram);
void lcd_man_thu(uint32_t giu_ms);   // 4 dải màu để kiểm tra đường truyền
