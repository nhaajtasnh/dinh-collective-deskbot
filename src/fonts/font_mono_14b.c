/*******************************************************************************
 * Size: 14 px
 * Bpp: 1
 * Opts: --bpp 1 --size 14 --format lvgl --lv-include lvgl.h --no-compress --font geist-mono-latin-700-normal.woff (@fontsource/geist-mono) --range 0x20-0x7E -o src/fonts/font_mono_14b.c
 ******************************************************************************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
#include "lvgl.h"
#else
#include "lvgl.h"
#endif

#ifndef FONT_MONO_14B
#define FONT_MONO_14B 1
#endif

#if FONT_MONO_14B

/*-----------------
 *    BITMAPS
 *----------------*/

/*Store the image of the glyphs*/
static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {
    /* U+0020 " " */
    0x0,

    /* U+0021 "!" */
    0xff, 0xfc, 0xf0,

    /* U+0022 "\"" */
    0xde, 0xf7, 0xbd, 0x80,

    /* U+0023 "#" */
    0x12, 0x36, 0x7f, 0x7f, 0x36, 0x24, 0x7e, 0x7e,
    0x6c, 0x6c,

    /* U+0024 "$" */
    0x10, 0x71, 0xf6, 0xfd, 0x7e, 0x1f, 0xf, 0xd7,
    0xad, 0xf9, 0xc1, 0x0,

    /* U+0025 "%" */
    0x63, 0x79, 0x3d, 0x9e, 0x86, 0x80, 0xf8, 0x76,
    0x7b, 0x2d, 0xa3, 0x80,

    /* U+0026 "&" */
    0x3c, 0x7e, 0x66, 0x66, 0x38, 0x79, 0xcf, 0xc7,
    0xfe, 0x7f,

    /* U+0027 "'" */
    0xff, 0xc0,

    /* U+0028 "(" */
    0x33, 0x19, 0x8c, 0x63, 0x18, 0xc3, 0x18, 0x60,

    /* U+0029 ")" */
    0x61, 0x8c, 0x31, 0x8c, 0x63, 0x19, 0x8c, 0xc0,

    /* U+002A "*" */
    0x1, 0x23, 0x3f, 0xfc, 0xc4, 0x80,

    /* U+002B "+" */
    0x30, 0x63, 0xff, 0xf3, 0x6, 0xc, 0x0,

    /* U+002C "," */
    0xf6,

    /* U+002D "-" */
    0xff, 0xc0,

    /* U+002E "." */
    0xf0,

    /* U+002F "/" */
    0xc, 0x30, 0xc6, 0x18, 0x63, 0xc, 0x31, 0x86,
    0x18, 0xc0,

    /* U+0030 "0" */
    0x38, 0xfb, 0xbe, 0x7d, 0x7a, 0xf9, 0xf7, 0x7c,
    0x70,

    /* U+0031 "1" */
    0x19, 0xf3, 0xe0, 0xc1, 0x83, 0x6, 0xc, 0xff,
    0xfc,

    /* U+0032 "2" */
    0x3c, 0xff, 0x98, 0x30, 0xe3, 0x1c, 0x20, 0xff,
    0xfc,

    /* U+0033 "3" */
    0x3c, 0xff, 0x98, 0xe1, 0xc0, 0xc1, 0xe3, 0xfe,
    0xf0,

    /* U+0034 "4" */
    0x1c, 0x1c, 0x3c, 0x2c, 0x6c, 0xcc, 0xff, 0xff,
    0xc, 0xc,

    /* U+0035 "5" */
    0x7e, 0xff, 0x7, 0xef, 0xf8, 0xc1, 0xe3, 0xfc,
    0xf0,

    /* U+0036 "6" */
    0x3c, 0xff, 0x87, 0xef, 0xf8, 0xf1, 0xe3, 0x7c,
    0x70,

    /* U+0037 "7" */
    0xff, 0xfc, 0x18, 0x61, 0x83, 0x4, 0x18, 0x30,
    0x60,

    /* U+0038 "8" */
    0x7d, 0xff, 0x1b, 0xe7, 0xd8, 0xf1, 0xe3, 0xfe,
    0xf8,

    /* U+0039 "9" */
    0x38, 0xfb, 0x1e, 0x3c, 0x7f, 0xdf, 0x87, 0xfc,
    0xf0,

    /* U+003A ":" */
    0xf0, 0xf,

    /* U+003B ";" */
    0xf0, 0xf, 0x60,

    /* U+003C "<" */
    0x6, 0x3f, 0xc6, 0xe, 0xf, 0x83, 0x81,

    /* U+003D "=" */
    0xff, 0xf0, 0x3f, 0xfc,

    /* U+003E ">" */
    0xc1, 0xe0, 0xf0, 0x71, 0xef, 0x38, 0x40,

    /* U+003F "?" */
    0x3c, 0xfd, 0x98, 0x30, 0xe3, 0x6, 0x0, 0x18,
    0x30,

    /* U+0040 "@" */
    0x1c, 0x62, 0x41, 0xfd, 0xed, 0xe5, 0xed, 0xed,
    0xb6, 0x80, 0x44, 0x3c,

    /* U+0041 "A" */
    0x1c, 0x1c, 0x3c, 0x3c, 0x36, 0x66, 0x7e, 0x7e,
    0x63, 0xc3,

    /* U+0042 "B" */
    0xf9, 0xfb, 0x36, 0x6f, 0x9f, 0xb1, 0xe3, 0xff,
    0xf8,

    /* U+0043 "C" */
    0x3c, 0xff, 0x9e, 0x3c, 0x18, 0x31, 0xf3, 0x7e,
    0x78,

    /* U+0044 "D" */
    0xf9, 0xfb, 0x3e, 0x3c, 0x78, 0xf1, 0xe7, 0xfd,
    0xf0,

    /* U+0045 "E" */
    0xff, 0xfc, 0x30, 0xff, 0xfc, 0x30, 0xff, 0xf0,

    /* U+0046 "F" */
    0xff, 0xff, 0x6, 0xf, 0xdf, 0xb0, 0x60, 0xc1,
    0x80,

    /* U+0047 "G" */
    0x3c, 0x7e, 0xe7, 0xc0, 0xcf, 0xcf, 0xc7, 0xe7,
    0x7f, 0x3b,

    /* U+0048 "H" */
    0xc7, 0x8f, 0x1e, 0x3f, 0xff, 0xf1, 0xe3, 0xc7,
    0x8c,

    /* U+0049 "I" */
    0xff, 0xf3, 0xc, 0x30, 0xc3, 0xc, 0xff, 0xf0,

    /* U+004A "J" */
    0x6, 0xc, 0x18, 0x30, 0x60, 0xf1, 0xe3, 0x7c,
    0x70,

    /* U+004B "K" */
    0xcf, 0x9b, 0x67, 0xcf, 0x1f, 0x36, 0x66, 0xcd,
    0x8c,

    /* U+004C "L" */
    0xc1, 0x83, 0x6, 0xc, 0x18, 0x30, 0x60, 0xff,
    0xfc,

    /* U+004D "M" */
    0xc7, 0xdf, 0xbf, 0x7e, 0xff, 0xf5, 0xeb, 0xd7,
    0x8c,

    /* U+004E "N" */
    0xc7, 0xcf, 0x9f, 0xbf, 0x7b, 0xf7, 0xe7, 0xcf,
    0x8c,

    /* U+004F "O" */
    0x38, 0xfb, 0xbe, 0x3c, 0x78, 0xf1, 0xf7, 0x7c,
    0x70,

    /* U+0050 "P" */
    0xf9, 0xff, 0x1e, 0x3f, 0xff, 0x30, 0x60, 0xc1,
    0x80,

    /* U+0051 "Q" */
    0x38, 0xfb, 0xbe, 0x3c, 0x78, 0xf5, 0xfb, 0x7c,
    0x70, 0x20, 0x40,

    /* U+0052 "R" */
    0xfd, 0xff, 0x1e, 0x3f, 0xdf, 0xb1, 0xe3, 0xc7,
    0x8c,

    /* U+0053 "S" */
    0x79, 0xff, 0x3e, 0x7, 0x3, 0xb1, 0xe3, 0xfe,
    0xf8,

    /* U+0054 "T" */
    0xff, 0xfc, 0x60, 0xc1, 0x83, 0x6, 0xc, 0x18,
    0x30,

    /* U+0055 "U" */
    0xc7, 0x8f, 0x1e, 0x3c, 0x78, 0xf1, 0xe3, 0xfe,
    0xf8,

    /* U+0056 "V" */
    0xe3, 0x63, 0x66, 0x66, 0x36, 0x36, 0x3c, 0x3c,
    0x1c, 0x18,

    /* U+0057 "W" */
    0xc3, 0xdb, 0x5b, 0x7b, 0x7b, 0x7b, 0x7e, 0x76,
    0x76, 0x76,

    /* U+0058 "X" */
    0x63, 0x66, 0x36, 0x3c, 0x1c, 0x1c, 0x3c, 0x36,
    0x66, 0x67,

    /* U+0059 "Y" */
    0xe7, 0x66, 0x66, 0x3c, 0x3c, 0x18, 0x18, 0x18,
    0x18, 0x18,

    /* U+005A "Z" */
    0xff, 0xfc, 0x38, 0xe1, 0x86, 0x18, 0x70, 0xff,
    0xfc,

    /* U+005B "[" */
    0xff, 0xf1, 0x8c, 0x63, 0x18, 0xc6, 0x31, 0xff,
    0x80,

    /* U+005C "\\" */
    0xc1, 0x6, 0x18, 0x20, 0xc3, 0x4, 0x18, 0x60,
    0x83, 0xc,

    /* U+005D "]" */
    0xff, 0xc6, 0x31, 0x8c, 0x63, 0x18, 0xc7, 0xff,
    0x80,

    /* U+005E "^" */
    0x30, 0xe6, 0x93, 0xcc,

    /* U+005F "_" */
    0xff, 0xfc,

    /* U+0060 "`" */
    0x66, 0x30,

    /* U+0061 "a" */
    0x78, 0xfb, 0x30, 0x67, 0xd9, 0xbf, 0xbb,

    /* U+0062 "b" */
    0xc1, 0x83, 0x77, 0xec, 0x78, 0xf1, 0xe3, 0xfd,
    0xb8,

    /* U+0063 "c" */
    0x38, 0xfb, 0x1e, 0xc, 0x18, 0xdf, 0x1c,

    /* U+0064 "d" */
    0x6, 0xd, 0xdb, 0xfc, 0x78, 0xf1, 0xe3, 0xfe,
    0xec,

    /* U+0065 "e" */
    0x38, 0xfb, 0x1f, 0xff, 0xf8, 0x1f, 0x1c,

    /* U+0066 "f" */
    0x1e, 0x7f, 0xff, 0xf3, 0x6, 0xc, 0x18, 0x30,
    0x60,

    /* U+0067 "g" */
    0x77, 0xff, 0x1e, 0x3c, 0x7f, 0xdd, 0xe3, 0x7e,
    0x78,

    /* U+0068 "h" */
    0xc3, 0xd, 0xbf, 0xcf, 0x3c, 0xf3, 0xcf, 0x30,

    /* U+0069 "i" */
    0x18, 0x33, 0xe7, 0xc1, 0x83, 0x6, 0xc, 0xff,
    0xfc,

    /* U+006A "j" */
    0xc, 0x3f, 0xff, 0xc, 0x30, 0xc3, 0xc, 0x3f,
    0xfe,

    /* U+006B "k" */
    0xc1, 0x83, 0x3e, 0x6d, 0x9e, 0x3e, 0x6e, 0xcd,
    0x8c,

    /* U+006C "l" */
    0xf1, 0xf0, 0x60, 0xc1, 0x83, 0x6, 0xc, 0xff,
    0xfc,

    /* U+006D "m" */
    0xf6, 0xff, 0xdb, 0xdb, 0xdb, 0xdb, 0xdb, 0xdb,

    /* U+006E "n" */
    0xdb, 0xfc, 0xf3, 0xcf, 0x3c, 0xf3,

    /* U+006F "o" */
    0x38, 0xfb, 0x1e, 0x3c, 0x78, 0xdf, 0x1c,

    /* U+0070 "p" */
    0xdd, 0xfb, 0x1e, 0x3c, 0x78, 0xff, 0x6e, 0xc1,
    0x80,

    /* U+0071 "q" */
    0x76, 0xff, 0x1e, 0x3c, 0x78, 0xdf, 0xbb, 0x6,
    0xc,

    /* U+0072 "r" */
    0xff, 0xfc, 0xc1, 0x83, 0x6, 0x3f, 0x7e,

    /* U+0073 "s" */
    0x79, 0xfb, 0x37, 0x1, 0xd9, 0xbf, 0x3c,

    /* U+0074 "t" */
    0x30, 0x63, 0xff, 0xf3, 0x6, 0xc, 0x18, 0x3e,
    0x3c,

    /* U+0075 "u" */
    0xcf, 0x3c, 0xf3, 0xcf, 0x3f, 0xdb,

    /* U+0076 "v" */
    0x63, 0x66, 0x66, 0x36, 0x34, 0x3c, 0x1c, 0x1c,

    /* U+0077 "w" */
    0xc3, 0xdb, 0x5b, 0x7b, 0x7a, 0x76, 0x76, 0x76,

    /* U+0078 "x" */
    0x66, 0x36, 0x3c, 0x1c, 0x1c, 0x3c, 0x66, 0x63,

    /* U+0079 "y" */
    0xc7, 0x8d, 0x9b, 0x62, 0xc7, 0xe, 0xc, 0x70,
    0xe0,

    /* U+007A "z" */
    0xff, 0xf1, 0xce, 0x73, 0x8f, 0xff,

    /* U+007B "{" */
    0x1c, 0xf3, 0xc, 0x30, 0xce, 0x38, 0x30, 0xc3,
    0xf, 0x1c,

    /* U+007C "|" */
    0xff, 0xff, 0xff,

    /* U+007D "}" */
    0xe3, 0xc3, 0xc, 0x30, 0xc1, 0xc7, 0x30, 0xc3,
    0x3c, 0xe0,

    /* U+007E "~" */
    0x6f, 0xfd, 0x80
};


/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 134, .box_w = 1, .box_h = 1, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1, .adv_w = 134, .box_w = 2, .box_h = 10, .ofs_x = 3, .ofs_y = 0},
    {.bitmap_index = 4, .adv_w = 134, .box_w = 5, .box_h = 5, .ofs_x = 2, .ofs_y = 5},
    {.bitmap_index = 8, .adv_w = 134, .box_w = 8, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 18, .adv_w = 134, .box_w = 7, .box_h = 13, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 30, .adv_w = 134, .box_w = 9, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 42, .adv_w = 134, .box_w = 8, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 52, .adv_w = 134, .box_w = 2, .box_h = 5, .ofs_x = 3, .ofs_y = 5},
    {.bitmap_index = 54, .adv_w = 134, .box_w = 5, .box_h = 12, .ofs_x = 2, .ofs_y = -2},
    {.bitmap_index = 62, .adv_w = 134, .box_w = 5, .box_h = 12, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 70, .adv_w = 134, .box_w = 6, .box_h = 8, .ofs_x = 1, .ofs_y = 3},
    {.bitmap_index = 76, .adv_w = 134, .box_w = 7, .box_h = 7, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 83, .adv_w = 134, .box_w = 2, .box_h = 4, .ofs_x = 3, .ofs_y = -2},
    {.bitmap_index = 84, .adv_w = 134, .box_w = 5, .box_h = 2, .ofs_x = 2, .ofs_y = 3},
    {.bitmap_index = 86, .adv_w = 134, .box_w = 2, .box_h = 2, .ofs_x = 3, .ofs_y = 0},
    {.bitmap_index = 87, .adv_w = 134, .box_w = 6, .box_h = 13, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 97, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 106, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 115, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 124, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 133, .adv_w = 134, .box_w = 8, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 143, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 152, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 161, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 170, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 179, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 188, .adv_w = 134, .box_w = 2, .box_h = 8, .ofs_x = 3, .ofs_y = 0},
    {.bitmap_index = 190, .adv_w = 134, .box_w = 2, .box_h = 10, .ofs_x = 3, .ofs_y = -2},
    {.bitmap_index = 193, .adv_w = 134, .box_w = 7, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 200, .adv_w = 134, .box_w = 6, .box_h = 5, .ofs_x = 1, .ofs_y = 2},
    {.bitmap_index = 204, .adv_w = 134, .box_w = 7, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 211, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 220, .adv_w = 134, .box_w = 8, .box_h = 12, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 232, .adv_w = 134, .box_w = 8, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 242, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 251, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 260, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 269, .adv_w = 134, .box_w = 6, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 277, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 286, .adv_w = 134, .box_w = 8, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 296, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 305, .adv_w = 134, .box_w = 6, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 313, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 322, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 331, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 340, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 349, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 358, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 367, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 376, .adv_w = 134, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 387, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 396, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 405, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 414, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 423, .adv_w = 134, .box_w = 8, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 433, .adv_w = 134, .box_w = 8, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 443, .adv_w = 134, .box_w = 8, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 453, .adv_w = 134, .box_w = 8, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 463, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 472, .adv_w = 134, .box_w = 5, .box_h = 13, .ofs_x = 2, .ofs_y = -2},
    {.bitmap_index = 481, .adv_w = 134, .box_w = 6, .box_h = 13, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 491, .adv_w = 134, .box_w = 5, .box_h = 13, .ofs_x = 2, .ofs_y = -2},
    {.bitmap_index = 500, .adv_w = 134, .box_w = 6, .box_h = 5, .ofs_x = 1, .ofs_y = 5},
    {.bitmap_index = 504, .adv_w = 134, .box_w = 7, .box_h = 2, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 506, .adv_w = 134, .box_w = 4, .box_h = 3, .ofs_x = 2, .ofs_y = 7},
    {.bitmap_index = 508, .adv_w = 134, .box_w = 7, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 515, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 524, .adv_w = 134, .box_w = 7, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 531, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 540, .adv_w = 134, .box_w = 7, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 547, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 556, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 565, .adv_w = 134, .box_w = 6, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 573, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 582, .adv_w = 134, .box_w = 6, .box_h = 12, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 591, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 600, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 609, .adv_w = 134, .box_w = 8, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 617, .adv_w = 134, .box_w = 6, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 623, .adv_w = 134, .box_w = 7, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 630, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 639, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 648, .adv_w = 134, .box_w = 7, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 655, .adv_w = 134, .box_w = 7, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 662, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 671, .adv_w = 134, .box_w = 6, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 677, .adv_w = 134, .box_w = 8, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 685, .adv_w = 134, .box_w = 8, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 693, .adv_w = 134, .box_w = 8, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 701, .adv_w = 134, .box_w = 7, .box_h = 10, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 710, .adv_w = 134, .box_w = 6, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 716, .adv_w = 134, .box_w = 6, .box_h = 13, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 726, .adv_w = 134, .box_w = 2, .box_h = 12, .ofs_x = 3, .ofs_y = -2},
    {.bitmap_index = 729, .adv_w = 134, .box_w = 6, .box_h = 13, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 739, .adv_w = 134, .box_w = 6, .box_h = 3, .ofs_x = 1, .ofs_y = 4}
};

/*---------------------
 *  CHARACTER MAPPING
 *--------------------*/



/*Collect the unicode lists and glyph_id offsets*/
static const lv_font_fmt_txt_cmap_t cmaps[] =
{
    {
        .range_start = 32, .range_length = 95, .glyph_id_start = 1,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    }
};



/*--------------------
 *  ALL CUSTOM DATA
 *--------------------*/

#if LV_VERSION_CHECK(8, 0, 0)
/*Store all the custom data of the font*/
static  lv_font_fmt_txt_glyph_cache_t cache;
static const lv_font_fmt_txt_dsc_t font_dsc = {
#else
static lv_font_fmt_txt_dsc_t font_dsc = {
#endif
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = 1,
    .bpp = 1,
    .kern_classes = 0,
    .bitmap_format = 0,
#if LV_VERSION_CHECK(8, 0, 0)
    .cache = &cache
#endif
};


/*-----------------
 *  PUBLIC FONT
 *----------------*/

/*Initialize a public general font descriptor*/
#if LV_VERSION_CHECK(8, 0, 0)
const lv_font_t font_mono_14b = {
#else
lv_font_t font_mono_14b = {
#endif
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 14,          /*The maximum line height required by the font*/
    .base_line = 2,             /*Baseline measured from the bottom of the line*/
#if !(LVGL_VERSION_MAJOR == 6 && LVGL_VERSION_MINOR == 0)
    .subpx = LV_FONT_SUBPX_NONE,
#endif
#if LV_VERSION_CHECK(7, 4, 0) || LVGL_VERSION_MAJOR >= 8
    .underline_position = -1,
    .underline_thickness = 1,
#endif
    .dsc = &font_dsc           /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
};



#endif /*#if FONT_MONO_14B*/

