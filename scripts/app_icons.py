# Icon app ESSENSE (JPG 512px trong Drive "Essense Full Pack") → RGB565A8 bo góc kiểu iOS.
from PIL import Image, ImageDraw
import sys
SRC='/tmp/claude-0/mock/'
ten={'money':'quy','calendar':'lich','setting':'cai_dat','things':'don_hang','mail':'hoa_don','weather':'thoi_tiet','homekit':'den','remote':'am_luong','security':'he_thong','camera':'chup_man','stock':'kho'}
out=['// Icon app bộ ESSENSE (Gray), RGB565 + kênh alpha (bo góc 22.5% kiểu iOS). Sinh bằng scripts/app_icons.py.','#include <lvgl.h>','']
def lam(n,sz):
    im=Image.open(SRC+n+'.jpg').convert('RGB').resize((sz*4,sz*4),Image.LANCZOS).resize((sz,sz),Image.LANCZOS)
    m=Image.new('L',(sz*4,sz*4),0); ImageDraw.Draw(m).rounded_rectangle([0,0,sz*4-1,sz*4-1],radius=int(sz*4*0.225),fill=255); m=m.resize((sz,sz),Image.LANCZOS)
    rgb=[]; 
    for (r,g,b) in im.getdata():
        v=((r>>3)<<11)|((g>>2)<<5)|(b>>3); rgb+= [v&0xFF, v>>8]
    return rgb+list(m.getdata())
for n,v in ten.items():
    for sz in (52,30):
        if sz==30 and v not in ('cai_dat','am_luong','he_thong','thoi_tiet','don_hang'): continue
        if sz==52 and v=='am_luong': continue
        px=lam(n,sz); var=f'app_{v}_{sz}'
        out.append(f'static const uint8_t {var}_px[] = {{')
        for i in range(0,len(px),32): out.append('  '+','.join(map(str,px[i:i+32]))+',')
        out.append('};')
        out.append(f'const lv_image_dsc_t {var} = {{ .header = {{ .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565A8, .flags = 0, .w = {sz}, .h = {sz}, .stride = {sz*2}, .reserved_2 = 0 }}, .data_size = sizeof({var}_px), .data = {var}_px, .reserved = NULL }};')
open('/tmp/claude-0/fw/src/icon_app.c','w').write('\n'.join(out)+'\n')
