#pragma once
// Màn app Đèn (2.2.0): nút nguồn lớn bên trái, độ sáng + ánh sáng trắng + màu bên phải.
// Bố cục ESSENSE Gray như màn app khác (lề 16, khoảng 12, "‹ Màn chính" + tiêu đề 26 px).
#include "den.h"

void md_mo();
bool md_dang_mo();
void md_dong();
void md_chay();                        // gọi trong loop: nhận trạng thái đèn, tự đóng khi để lâu
void md_ve(const DenTrangThai &t);     // tách ra để dựng ảnh xem trước trên máy
