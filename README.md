# deskbot — màn hình tiền về ở Studio (firmware)

Firmware PlatformIO (Arduino-ESP32 4.0 (pioarduino) + LVGL 9.2) cho bo ES3C35P. Bo hỏi server
`GET /man-hinh/tien-ve` (header `X-Man-Hinh-Token`) mỗi 4 giây, hiện tổng tiền vào hôm nay
và các khoản mới nhất, kêu "ting ting" khi có tiền khách.

- Hướng dẫn nạp trên Mac: `HUONG-DAN-NAP.md` — bản đầy đủ nằm trong tài liệu nội bộ, không đưa lên repo vì có địa chỉ server.
- Ảnh xem trước giao diện (dựng bằng chính code LVGL trên máy tính): `xem-truoc/`.

| File | Việc |
|---|---|
| `src/cau_hinh.h` | Chân của bo (theo LCDwiki), chu kỳ hỏi, phiên bản |
| `src/man_hinh_lcd.cpp` | Driver ST77922 QSPI tối giản, chuỗi khởi động của hãng (trích từ firmware demo LVGL trong bộ Quick Start ES3C35P) |
| `src/giao_dien.cpp` | Giao diện 480×320 kiểu Notion, cùng bảng màu trang quầy/Studio của web (font Inter có dấu, `src/fonts/`) |
| `src/tien_ve.cpp` | Task nền gọi server, đọc JSON |
| `src/am_thanh.cpp` | Tiếng ting (I2S + codec ES8311 ở 0x18; ampli bật bằng IO1 mức thấp) |
| `src/cam_ung.cpp` | Cảm ứng nằm trong chính chip ST77922 (Sitronix, I2C 0x55); dự phòng FT6x36/GT911 |
| `src/chup_man.cpp` | Chụp màn qua Wi-Fi: trang `/` + ảnh `/anh.bmp` (cổng 80, mDNS `deskbot.local`) |
| `src/cai_dat.cpp` | Lưu Wi-Fi/token trong bo + trang cài đặt 192.168.4.1 |

Token **không** nằm trong firmware: nhập qua trang cài đặt, lưu trong NVS của bo.

## Ra bản mới (từ 1.4)

Tăng `FW_SO` và `PHIEN_BAN` trong `src/cau_hinh.h` (14 ↔ "1.4"), đẩy lên `main`. GitHub Actions
(`.github/workflows/build.yml`) build và đăng Release `v1.5` kèm `firmware.bin` + `phien-ban.txt`.
Màn tự hỏi lúc bật và mỗi 6 giờ (nút **Cập nhật** ở bảng Thông tin để hỏi ngay), thấy số lớn hơn thì
tải và tự khởi động lại. Đẩy code mà không tăng `FW_SO` thì chỉ build kiểm tra. Bản hỏng giữa chừng
thì bo vẫn chạy bản cũ; nạp qua USB vẫn luôn dùng được.

## Lịch sử và việc cần làm

Xem `CHANGELOG.md` (mục `[Unreleased]` là việc đang chờ).
