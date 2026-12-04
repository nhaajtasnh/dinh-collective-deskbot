"""Sinh src/logo_qr.c: chữ 庭 giữa mã QR thanh toán (màn QR tại quầy, 3.0.0).

Nguồn: ảnh `_DAU` nhúng trong `utils/vietqr_logo.py` của sidebot/matebot (Logo.svg
Nhật Ánh gửi 14/10/2026) — cùng logo với QR công ty trên Discord và trang checkout.
Chạy: python3 scripts/logo_qr.py <đường dẫn _DAU.png> (ảnh xám 160×160, chữ đen nền trắng).
Ra ảnh A8 55×55 (= (13 - 2) ô × 5 px, cỡ logo với mã 49 ô vẽ 5 px/ô); bo phóng theo cỡ ô thật.
"""
import sys
from PIL import Image

N = 55
im = Image.open(sys.argv[1]).convert("L").resize((N, N), Image.LANCZOS)
px = [255 - v for v in im.tobytes()]
rows = [",".join(str(v) for v in px[y * N:(y + 1) * N]) for y in range(N)]
out = f"""// Logo 庭 giữa mã QR thanh toán — sinh bằng scripts/logo_qr.py, đừng sửa tay.
// A8 {N}×{N}, cùng logo với QR công ty bên sidebot/matebot (utils/vietqr_logo.py).
#include <lvgl.h>

static const uint8_t logo_qr_px[] = {{
  {(','+chr(10)+'  ').join(rows)}
}};

const lv_image_dsc_t logo_qr = {{
  .header = {{ .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_A8, .flags = 0, .w = {N}, .h = {N}, .stride = {N}, .reserved_2 = 0 }},
  .data_size = sizeof(logo_qr_px),
  .data = logo_qr_px,
  .reserved = NULL,
}};
"""
open("src/logo_qr.c", "w").write(out)
