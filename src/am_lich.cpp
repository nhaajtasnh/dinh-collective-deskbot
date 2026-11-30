#include "am_lich.h"
#include <math.h>
#include <stdio.h>

static const double TZ = 7.0;

static long jd(int dd, int mm, int yy) {
  int a = (14 - mm) / 12, y = yy + 4800 - a, m = mm + 12 * a - 3;
  return dd + (153 * m + 2) / 5 + 365L * y + y / 4 - y / 100 + y / 400 - 32045;
}

static double trang_moi(int k) {
  double T = k / 1236.85, T2 = T * T, T3 = T2 * T, dr = M_PI / 180;
  double Jd1 = 2415020.75933 + 29.53058868 * k + 0.0001178 * T2 - 0.000000155 * T3;
  Jd1 += 0.00033 * sin((166.56 + 132.87 * T - 0.009173 * T2) * dr);
  double M = 359.2242 + 29.10535608 * k - 0.0000333 * T2 - 0.00000347 * T3;
  double Mpr = 306.0253 + 385.81691806 * k + 0.0107306 * T2 + 0.00001236 * T3;
  double F = 21.2964 + 390.67050646 * k - 0.0016528 * T2 - 0.00000239 * T3;
  double C1 = (0.1734 - 0.000393 * T) * sin(M * dr) + 0.0021 * sin(2 * dr * M);
  C1 -= 0.4068 * sin(Mpr * dr); C1 += 0.0161 * sin(dr * 2 * Mpr); C1 -= 0.0004 * sin(dr * 3 * Mpr);
  C1 += 0.0104 * sin(dr * 2 * F); C1 -= 0.0051 * sin(dr * (M + Mpr)); C1 -= 0.0074 * sin(dr * (M - Mpr));
  C1 += 0.0004 * sin(dr * (2 * F + M)); C1 -= 0.0004 * sin(dr * (2 * F - M)); C1 -= 0.0006 * sin(dr * (2 * F + Mpr));
  C1 += 0.0010 * sin(dr * (2 * F - Mpr)); C1 += 0.0005 * sin(dr * (2 * Mpr + M));
  double dt = T < -11 ? 0.001 + 0.000839 * T + 0.0002261 * T2 - 0.00000845 * T3 - 0.000000081 * T * T3
                      : -0.000278 + 0.000265 * T + 0.000262 * T2;
  return Jd1 + C1 - dt;
}
static long ngay_trang_moi(int k) { return (long)floor(trang_moi(k) + 0.5 + TZ / 24); }

static int kinh_do_mat_troi(long ngay) {
  double jdn = ngay - 0.5 - TZ / 24;
  double T = (jdn - 2451545.0) / 36525, T2 = T * T, dr = M_PI / 180;
  double M = 357.52910 + 35999.05030 * T - 0.0001559 * T2 - 0.00000048 * T * T2;
  double L0 = 280.46645 + 36000.76983 * T + 0.0003032 * T2;
  double DL = (1.914600 - 0.004817 * T - 0.000014 * T2) * sin(dr * M);
  DL += (0.019993 - 0.000101 * T) * sin(dr * 2 * M) + 0.000290 * sin(dr * 3 * M);
  double L = (L0 + DL) * dr;
  L -= M_PI * 2 * floor(L / (M_PI * 2));
  return (int)(L / M_PI * 6);
}

static long thang_11(int yy) {
  long off = jd(31, 12, yy) - 2415021;
  int k = (int)(off / 29.530588853);
  long nm = ngay_trang_moi(k);
  if (kinh_do_mat_troi(nm) >= 9) nm = ngay_trang_moi(k - 1);
  return nm;
}

static int lech_thang_nhuan(long a11) {
  int k = (int)((a11 - 2415021.076998695) / 29.530588853 + 0.5);
  int i = 1, last, arc = kinh_do_mat_troi(ngay_trang_moi(k + i));
  do { last = arc; i++; arc = kinh_do_mat_troi(ngay_trang_moi(k + i)); } while (arc != last && i < 14);
  return i - 1;
}

AmLich am_lich(int dd, int mm, int yy) {
  long n = jd(dd, mm, yy);
  int k = (int)((n - 2415021.076998695) / 29.530588853);
  long dau = ngay_trang_moi(k + 1);
  if (dau > n) dau = ngay_trang_moi(k);
  long a11 = thang_11(yy), b11 = a11;
  int nam;
  if (a11 >= dau) { nam = yy; a11 = thang_11(yy - 1); }
  else { nam = yy + 1; b11 = thang_11(yy + 1); }
  AmLich r;
  r.ngay = (int)(n - dau + 1);
  int diff = (int)((dau - a11) / 29);
  r.nhuan = false;
  r.thang = diff + 11;
  if (b11 - a11 > 365) {
    int l = lech_thang_nhuan(a11);
    if (diff >= l) { r.thang = diff + 10; if (diff == l) r.nhuan = true; }
  }
  if (r.thang > 12) r.thang -= 12;
  if (r.thang >= 11 && diff < 4) nam -= 1;
  r.nam = nam;
  return r;
}

const char *can_chi_nam(int nam) {
  static const char *CAN[] = {"Giáp", "Ất", "Bính", "Đinh", "Mậu", "Kỷ", "Canh", "Tân", "Nhâm", "Quý"};
  static const char *CHI[] = {"Tý", "Sửu", "Dần", "Mão", "Thìn", "Tỵ", "Ngọ", "Mùi", "Thân", "Dậu", "Tuất", "Hợi"};
  static char b[24];
  snprintf(b, sizeof b, "%s %s", CAN[(nam + 6) % 10], CHI[(nam + 8) % 12]);
  return b;
}
