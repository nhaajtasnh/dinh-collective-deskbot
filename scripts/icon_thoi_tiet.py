from PIL import Image, ImageDraw
import math
S=8; N=20   # 20x20 px, vẽ ×8 rồi thu nhỏ (A8 khử răng cưa)
def P(*v): return [x*S for x in v]
def cloud(d,cx,cy,s,c):
    d.ellipse(P(cx-s*.55,cy-s*.05,cx-s*.05,cy+s*.45),fill=c)
    d.ellipse(P(cx-s*.3,cy-s*.4,cx+s*.25,cy+s*.15),fill=c)
    d.ellipse(P(cx+s*.0,cy-s*.15,cx+s*.55,cy+s*.4),fill=c)
    d.rounded_rectangle(P(cx-s*.5,cy+s*.05,cx+s*.5,cy+s*.45),radius=s*.2*S,fill=c)
def sun(d,cx,cy,s,c):
    r=s*.22; d.ellipse(P(cx-r,cy-r,cx+r,cy+r),fill=c)
    for k in range(8):
        a=k*math.pi/4; d.line(P(cx+math.cos(a)*s*.32,cy+math.sin(a)*s*.32,cx+math.cos(a)*s*.45,cy+math.sin(a)*s*.45),fill=c,width=int(s*.08*S))
def ve(kind):
    im=Image.new('L',(N*S,N*S),0); d=ImageDraw.Draw(im); cx=cy=N/2; s=N*.85
    if kind=='sun': sun(d,cx,cy,s*1.05,255)
    elif kind=='cloud': cloud(d,cx,cy-s*.05,s,255)
    elif kind=='cloudsun':
        sun(d,cx+s*.18,cy-s*.18,s*.8,255); d.ellipse(P(cx-s*.6,cy-s*.2,cx+s*.3,cy+s*.5),fill=0); cloud(d,cx-s*.08,cy+s*.05,s*.85,255)
    elif kind=='rain':
        cloud(d,cx,cy-s*.2,s,255)
        for k in (-.25,0,.25): d.line(P(cx+k*s,cy+s*.32,cx+k*s-s*.08,cy+s*.5),fill=255,width=int(s*.08*S))
    elif kind=='storm':
        cloud(d,cx,cy-s*.2,s,255)
        d.polygon(P(cx+.02*s,cy+.22*s, cx-.14*s,cy+.42*s, cx-.01*s,cy+.42*s, cx-.08*s,cy+.58*s, cx+.14*s,cy+.34*s, cx+.01*s,cy+.34*s),fill=255)
    elif kind=='fog':
        for k,w in ((-.25,.8),(0,.9),(.25,.7)): d.rounded_rectangle(P(cx-s*w/2,cy+k*s-s*.05,cx+s*w/2,cy+k*s+s*.05),radius=s*.05*S,fill=255)
    elif kind=='moon':
        r=s*.36; d.ellipse(P(cx-r,cy-r,cx+r,cy+r),fill=255); d.ellipse(P(cx-r+s*.22,cy-r-s*.1,cx+r+s*.22,cy+r-s*.1),fill=0)
    return im.resize((N,N),Image.LANCZOS)
kinds=['sun','cloudsun','cloud','rain','storm','fog','moon']
out=['// Icon thời tiết dạng đặc (phỏng bộ icon Widgy), A8 20×20, tô màu khi vẽ. Sinh bằng icons.py.','#include <lvgl.h>','']
for k in kinds:
    px=list(ve(k).getdata())
    out.append(f'static const uint8_t tt_{k}_px[] = {{'); 
    for i in range(0,len(px),20): out.append('  '+','.join(map(str,px[i:i+20]))+',')
    out.append('};')
    out.append(f'const lv_image_dsc_t icon_tt_{k} = {{ .header = {{ .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_A8, .flags = 0, .w = {N}, .h = {N}, .stride = {N}, .reserved_2 = 0 }}, .data_size = sizeof(tt_{k}_px), .data = tt_{k}_px, .reserved = NULL }};')
open('/tmp/claude-0/fw/src/icon_thoi_tiet.c','w').write('\n'.join(out)+'\n')
sheet=Image.new('L',(N*len(kinds)*3,N*3),0)
for i,k in enumerate(kinds): sheet.paste(ve(k).resize((N*3,N*3),Image.NEAREST),(i*N*3,0))
sheet.save('icons.png')
