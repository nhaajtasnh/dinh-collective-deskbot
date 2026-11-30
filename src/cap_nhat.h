#pragma once
#include <Arduino.h>
// Tự cập nhật qua mạng (OTA, từ 1.4). GitHub Actions của repo firmware build mỗi lần
// đẩy code lên nhánh main mà FW_SO tăng, đăng Release kèm `firmware.bin` và `phien-ban.txt`
// (chỉ một số: FW_SO). Bo hỏi file số đó lúc bật và mỗi 6 giờ; lớn hơn FW_SO của mình
// thì tải `firmware.bin` vào ô app còn lại rồi khởi động lại. Hỏng giữa chừng → vẫn
// chạy bản cũ. Bảng Thông tin có nút "Cập nhật" để hỏi ngay.
enum KetQuaCapNhat { CN_MOI_NHAT, CN_CO_BAN_MOI, CN_LOI };
KetQuaCapNhat cap_nhat_kiem_tra(int &so_moi);     // chỉ hỏi số phiên bản
bool cap_nhat_cai();                               // tải + ghi + khởi động lại (không trả về nếu được)
const char *cap_nhat_loi();                        // lỗi gần nhất, để hiện lên màn
