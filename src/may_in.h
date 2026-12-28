#pragma once
#include <Arduino.h>

// Tự in nhãn vận đơn (3.2.0, 28/12/2026). Máy tem Xprinter XP-D465B ở Studio vào cùng Wi-Fi,
// nghe lệnh in thô (TSPL) ở cổng TCP 9100. Render không với tới mạng Studio nên bo làm người
// đưa thư: sidebot dựng sẵn từng byte lệnh in (`utils/man_hinh_in.py`), bo chỉ tải về rồi chép
// nguyên khối sang máy in. IP máy in nhập ở trang deskbot.local/may-in (có mã PIN),
// lưu NVS khoá "may_in" — KHÔNG ghi vào firmware (repo công khai). Trống = tắt tính năng.

void may_in_bat_dau();                        // sau cai_dat_doc()
bool may_in_co();                             // đã đặt IP chưa
void may_in_ip(char *out, size_t n);          // bản sao an toàn giữa hai task
bool may_in_dat_ip(const String &ip);         // kiểm IPv4 rồi lưu NVS; "" = tắt. false = sai dạng
// Gửi nguyên khối byte sang <ip>:9100. Giữ kết nối thêm ~2 s sau khi gửi hết: máy bỏ lệnh nếu
// đóng ngay (thử tay 28/12 bằng nc). Trả "" khi ổn, hoặc câu lỗi ngắn.
String may_in_gui(const uint8_t *data, size_t n);
// Trang web xin "In thử": task tiền về in một nhãn chữ nhỏ ở lượt kế tiếp.
void may_in_xin_thu();
bool may_in_lay_xin_thu();
// Kết quả lượt in gần nhất cho màn hình (toast) và trang web.
void may_in_ghi_ket_qua(const char *chu, bool ok);
bool may_in_lay_bao(char *out, size_t n, bool *ok);   // true = có tin mới cho toast
String may_in_lan_cuoi();
