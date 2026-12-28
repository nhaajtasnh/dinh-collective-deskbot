#pragma once
#include <Arduino.h>
#include "man_qr.h"

struct GiaoDich {
  uint32_t seq = 0;
  int64_t so_tien = 0;               // âm = tiền ra (2.3.0)
  String id, noi_dung, nguoi_gui, quy, gio;   // id = id Casso (chạm dòng → chi tiết, 2.4.0)
  bool noi_bo = false;
};

struct TrangThai {
  String phien, bay_gio, hom_nay;
  uint32_t moi_nhat = 0;
  int64_t tong_hom_nay = 0;
  int so_luot = 0;
  int64_t tong_ra = 0;                // tổng đã chi hôm nay (số dương, không gồm nội bộ)
  int so_luot_ra = 0;
  bool tong_co_the_thieu = false;
  // Chấm "Hệ thống" góc trái thanh trên (2.6.0): sidebot tóm tắt sẵn. mau rỗng = sidebot cũ → ẩn.
  String ht_mau, ht_chu;
  GiaoDich gd[12];
  int n = 0;
  // Màn QR tại quầy (3.0.0): sidebot cũ không gửi `quay` → co_quay = false, không đụng gì.
  bool co_quay = false;
  struct { char id[40], ten[48]; } quay_ds[6];
  int n_quay = 0;
  char quay_id[40] = "", quay_ten[48] = "";   // quầy sidebot đang dùng cho bo (hội chợ hết → Studio)
  QrDon qr = {};                               // qr.ma rỗng = không có đơn chờ
  // Tự in nhãn vận đơn (3.2.0): chỉ khi bo đã đặt IP máy in (gửi `&in=1`). in_id rỗng = không có.
  char in_id[16] = "", in_ma[24] = "";
  uint32_t in_byte = 0;
};

// Chạy một task nền hỏi server mỗi HOI_MOI_MS. Không chặn giao diện.
void tien_ve_bat_dau();
// Lấy bản mới nhất nếu có (true = có dữ liệu mới kể từ lần lấy trước).
bool tien_ve_lay(TrangThai &out);
// Mbed TLS chỉ dùng RAM trong; hai phiên TLS cùng lúc (hỏi tiền về + tải bản mới) dễ hết RAM.
// Ai mở HTTPS thì giữ khoá này.
void tls_khoa();
void tls_mo();
void tien_ve_dong_ket_noi();   // đóng kết nối giữ sẵn (gọi khi đang giữ tls_khoa)
// Lỗi lần hỏi gần nhất: 0 = ổn; >0 mã HTTP; <0 lỗi mạng. Số lần lỗi liên tiếp.
int tien_ve_loi(int *lien_tiep = nullptr);
// millis() lần cuối task tiền về đi hết một vòng (2.7.1: loop() khởi động lại bo nếu đứng quá lâu).
uint32_t tien_ve_nhip();

// Chẩn đoán gửi kèm mỗi lượt hỏi (3.1.1): sidebot không đọc, nhưng log truy cập trên Render ghi
// nguyên query → đọc được lý do khởi động lại + RAM theo thời gian mà không cần cầm bo.
// main.cpp đặt một lần lúc khởi động (chuỗi đã mã hoá URL, chỉ chữ/số/dấu chấm/gạch).
void tien_ve_dat_chan_doan(const char *kd);
