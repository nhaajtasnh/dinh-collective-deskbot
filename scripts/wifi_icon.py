# Biểu tượng Wi-Fi kiểu iOS (3 vạch hình quạt), A8: nền (cả 3 vạch, tô xám) + 1/2/3 vạch (tô đậm).
from PIL import Image, ImageDraw
S=8; W,H=18,14
def ve(n):
    im=Image.new('L',(W*S,H*S),0); d=ImageDraw.Draw(im)
    cx,cy=W*S/2,(H-0.5)*S
    bands=[(0,4.3),(6.0,9.0),(10.6,13.4)]
    for i,(r0,r1) in reversed(list(enumerate(bands))):
        if i>=n: continue
        R=r1*S; d.pieslice([cx-R,cy-R,cx+R,cy+R],225,315,fill=255)
        if r0>0: R=r0*S; d.pieslice([cx-R,cy-R,cx+R,cy+R],225,315,fill=0)
    return im.resize((W,H),Image.LANCZOS)
out=['// Biểu tượng Wi-Fi kiểu iOS, A8 18×14 (scripts/wifi_icon.py).','#include <lvgl.h>','']
for n in (1,2,3):
    px=list(ve(n).getdata()); v=f'wifi_{n}'
    out.append(f'static const uint8_t {v}_px[] = {{'+','.join(map(str,px))+'};')
    out.append(f'const lv_image_dsc_t {v} = {{ .header = {{ .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_A8, .flags = 0, .w = {W}, .h = {H}, .stride = {W}, .reserved_2 = 0 }}, .data_size = sizeof({v}_px), .data = {v}_px, .reserved = NULL }};')
open('/tmp/claude-0/fw/src/icon_wifi.c','w').write('\n'.join(out)+'\n')
ve(3).resize((W*8,H*8),Image.NEAREST).save('wifi.png')
