#pragma once
// Chọn Wi-Fi ngay trên màn (2.8.0), kiểu terminal đen/trắng như màn vào Wi-Fi: dò mạng xung
// quanh, chạm một mạng — mạng đã lưu thì vào luôn, mạng mới thì gõ mật khẩu bằng bàn phím
// trên màn. Không phải quét QR nữa; QR (trang 192.168.4.1) chỉ còn để đổi token / server.
// Không gọi WiFi.* trong module này: main dò mạng rồi đưa danh sách vào (cw_dat_ds).

struct MangWifi { char ten[33]; int rssi; bool da_luu; bool mo; };   // mo = không mật khẩu

enum CwKetQua { CW_KHONG, CW_CHON, CW_DO_LAI, CW_QR, CW_HUY };

void cw_mo(const char *ly_do);                    // mở màn, hiện "scanning"
void cw_dat_ds(const MangWifi *ds, int n);        // kết quả dò (n = -1: dò lỗi)
bool cw_dang_mo();
void cw_dong();
// Người dùng vừa làm gì: CW_CHON thì ten/mk là mạng đã chọn (mk rỗng với mạng đã lưu / mạng mở).
CwKetQua cw_ket_qua(char *ten, int n_ten, char *mk, int n_mk, bool *da_luu);
