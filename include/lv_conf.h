// Cấu hình LVGL 9.2 tối giản cho màn hình báo tiền về. Mọi thứ không ghi ở đây
// lấy mặc định của LVGL (lv_conf_internal.h).
#pragma once
#define LV_CONF_H
#define LV_COLOR_DEPTH 16
#define LV_USE_STDLIB_MALLOC  LV_STDLIB_CUSTOM // src/lv_bo_nho.c: mọi cấp phát LVGL vào PSRAM (2.1.1)
#define LV_USE_STDLIB_STRING  LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB
#define LV_DEF_REFR_PERIOD 20
#define LV_USE_LOG 0
#define LV_USE_OS LV_OS_NONE
#define LV_DRAW_SW_SUPPORT_RGB565 1

#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

#define LV_USE_LABEL 1
#define LV_USE_QRCODE 1
#define LV_USE_IMAGE 1
#define LV_USE_LINE 1
#define LV_LABEL_LONG_TXT_HINT 1
#define LV_USE_SNAPSHOT 1
