// Chân của bo ES3C35P — chép từ trang LCDwiki "3.5inch ESP32-S3 Display" (đọc 30/11/2026).
#pragma once

// Màn ST77922, QSPI. RST nối chung EN (reset cùng chip), nên không có chân RST riêng.
#define LCD_CS     10
#define LCD_CLK    12
#define LCD_D0     11
#define LCD_D1     13
#define LCD_D2     14
#define LCD_D3      9
#define LCD_BL     41      // mức cao = sáng
// 20 MHz thay vì 40: bản 30/11 lên sọc ngang ở vùng tô màu, hạ tốc để loại trừ lỗi đường truyền.
#define LCD_PCLK_HZ (20 * 1000 * 1000)
#define LCD_W     320      // cạnh ngắn (dọc gốc của tấm màn)
#define LCD_H     480

// I2C chung: cảm ứng + codec âm thanh + cổng I2C ngoài
#define I2C_SDA    38
#define I2C_SCL    39
#define TP_RST     48      // mức thấp = reset
#define TP_INT     47

// Âm thanh
#define PA_EN       1      // mức THẤP = bật loa
#define I2S_MCLK   17
#define I2S_BCLK   18
#define I2S_WS     21
#define I2S_DOUT   15      // ESP32 → codec → loa
#define I2S_DIN    16      // mic → ESP32 (chưa dùng)

#define RGB_LED    40
#define BAT_ADC     8

// Màn đặt NGANG trong vỏ nêm (cạnh dài nằm ngang).
#define UI_W      480
#define UI_H      320

#define SERVER_MAC_DINH ""   // nhập ở trang cài đặt; không ghi địa chỉ server vào code công khai
#define HOI_MOI_MS      4000   // bao lâu hỏi server một lần
// Đổi CẢ HAI khi ra bản mới: FW_SO là số nguyên bo dùng để so. Từ 1.9.1 dùng 3 chữ số
// (191 = 1.9.1, 200 = 2.0.0; bản cũ 15 = 1.5 vẫn nhỏ hơn nên so vẫn đúng). Tăng FW_SO rồi
// đẩy lên main là GitHub Actions tự build + đăng Release, các bo tự cập nhật.
#define FW_SO           300
#define PHIEN_BAN       "3.0.0"

// Giờ ra bản: CI truyền -DRA_BAN=23h15-30.11.2026 (giờ VN); bản tự build trên máy thì không có.
#define _CHUOI2(x) #x
#define _CHUOI(x) _CHUOI2(x)
#ifdef RA_BAN
#define GIO_RA_BAN _CHUOI(RA_BAN)
#else
#define GIO_RA_BAN ""
#endif
// Nơi bo tải bản mới: Release mới nhất của repo firmware.
#define OTA_GOC         "https://github.com/nhaajtasnh/dinh-collective-deskbot/releases/latest/download/"
