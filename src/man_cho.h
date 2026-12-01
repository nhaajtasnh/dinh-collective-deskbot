#pragma once
// Màn chờ 2.0: đồng hồ lật kiểu Widgy (ESSENSE Gray). Vào sau 2 phút không chạm, chạm để về.
// Bố cục (01/12/2026, Nhật Ánh chốt): lề ngoài 16, khoảng cách khối 12; đầu màn = dương lịch +
// âm lịch (trái) + chip tiền về gần nhất (phải); 2 thẻ lật 24h chạm lề; hàng cuối = thời tiết
// hiện tại (trái) | 7 ngày tới (phải). Chỉ dùng LVGL nên dựng được trên máy (host).
#include <stdint.h>

enum IconTT { TT_NANG, TT_NANG_MAY, TT_MAY, TT_MUA, TT_DONG, TT_SUONG, TT_TRANG };

struct MCThoiTiet {
  bool co = false;
  const char *trang_thai = "";   // "Nhiều mây"
  const char *noi = "Hà Nội";
  int nhiet = 0, cao = 0, thap = 0;
  const char *thu[7] = {};        // "T4"… "CN"
  IconTT icon[7] = {};
  int nhiet7[7] = {};
};

void mc_tao();
void mc_mo();
bool mc_dang_mo();
bool mc_da_cham();                                  // đọc xong thì xoá
void mc_gio(int gio, int phut, const char *duong_lich, const char *am_lich);
void mc_thoi_tiet(const MCThoiTiet &t);
void mc_thoi_tiet_loi(const char *chu);           // chưa có dữ liệu: ghi lý do thay "đang tải"
void mc_tien(const char *so_tien, const char *chi_tiet, bool ra = false);   // so_tien rỗng = ẩn chip; ra = chấm đỏ gạch
