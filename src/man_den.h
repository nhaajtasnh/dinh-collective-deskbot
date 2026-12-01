#pragma once
// App Đèn (2.3.0): màn danh sách kiểu Apple Home — mỗi phòng một mục, mỗi đèn một ô (sáng =
// ô trắng bóng vàng, tắt = ô sẫm); chạm ô = bật/tắt, giữ lâu = màn chỉnh một đèn (độ sáng,
// ánh sáng trắng, màu). Bố cục ESSENSE Gray như màn app khác.
#include "den.h"

void md_mo();
bool md_dang_mo();
void md_dong();
void md_chay();                                  // gọi trong loop
// Tách ra để dựng ảnh xem trước trên máy.
void md_ve(const DsDen &ds);
void md_mo_den(int i);                           // màn chỉnh một đèn
