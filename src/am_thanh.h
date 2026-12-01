#pragma once
#include <Arduino.h>
// Wire phải begin() trước (I2C chung 38/39).
bool am_thanh_bat_dau();      // false = không thấy codec, vẫn thử phát qua I2S
void am_thanh_ting(int so_lan = 1);  // không chặn: phát trong task nền
void am_thanh_ra(int so_lan = 1);    // tiếng tiền ra (2.3.0): hai nốt đi xuống, nhỏ hơn ting
const char *am_thanh_codec();  // tên codec dò được, để hiện ở màn thông tin
void am_thanh_dat_am_luong(int phan_tram);   // 1–100 → DAC −24…0 dB (0 thì nơi gọi tự im lặng)
