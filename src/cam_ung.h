#pragma once
#include <stdint.h>
bool cam_ung_bat_dau();                      // Wire đã begin()
bool cam_ung_doc(int16_t &x, int16_t &y);    // toạ độ gốc của tấm màn (dọc 320×480)
const char *cam_ung_chip();
// Một dòng chẩn đoán ngắn cho màn chính (v1.2, tạm): chip nào, I2C thấy gì,
// đã nhận bao nhiêu lần chạm và toạ độ thô lần cuối.
const char *cam_ung_chan();
