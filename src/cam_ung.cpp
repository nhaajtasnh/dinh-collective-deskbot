// Cảm ứng điện dung. Firmware demo của hãng dùng driver "touch_st77922": cảm ứng
// nằm NGAY TRONG chip màn ST77922 (Sitronix), giao thức như esp_lcd_touch_st7123
// của Espressif — địa chỉ 0x55, thanh ghi 16-bit big-endian, đọc bằng repeated start.
// Vẫn dò thêm FT6x36 / GT911 cho chắc.
//
// v1.2 (30/11/2026): v1.1 không nhận chạm trên bo thật. Đổi theo đúng driver
// Espressif (đọc 0x0009 = số điểm tối đa rồi đọc cả khối báo cáo 7 byte/điểm),
// chờ chip khởi động lâu hơn, dò lại mỗi 2 giây nếu lúc bật chưa thấy chip, và
// in một dòng chẩn đoán lên màn để chụp ảnh gửi lại thay cho Serial Monitor.
#include "cam_ung.h"
#include "cau_hinh.h"
#include <Arduino.h>
#include <Wire.h>

enum Loai { KHONG, ST, FT, GT };
static Loai loai = KHONG;
static uint8_t addr = 0;
static char ds_i2c[48] = "";
static uint32_t so_cham = 0, so_loi = 0, lan_do_cuoi = 0;
static int16_t x_cuoi = -1, y_cuoi = -1;
static uint8_t adv_cuoi = 0;
static char chan[96];

static bool co(uint8_t a) { Wire.beginTransmission(a); return Wire.endTransmission() == 0; }

static bool doc8(uint8_t reg, uint8_t *b, int n) {
  Wire.beginTransmission(addr); Wire.write(reg);
  if (Wire.endTransmission(false)) return false;
  return Wire.requestFrom((int)addr, n) == n && Wire.readBytes(b, n) == (size_t)n;
}

static bool doc16(uint16_t reg, uint8_t *b, int n) {
  Wire.beginTransmission(addr); Wire.write(reg >> 8); Wire.write(reg & 0xff);
  if (Wire.endTransmission(false)) return false;
  return Wire.requestFrom((int)addr, n) == n && Wire.readBytes(b, n) == (size_t)n;
}

static void ghi16(uint16_t reg, uint8_t v) {
  Wire.beginTransmission(addr); Wire.write(reg >> 8); Wire.write(reg & 0xff); Wire.write(v);
  Wire.endTransmission();
}

static void quet_i2c() {
  int k = 0;
  ds_i2c[0] = 0;
  for (uint8_t a = 1; a < 127 && k < (int)sizeof(ds_i2c) - 6; a++)
    if (co(a)) k += snprintf(ds_i2c + k, sizeof(ds_i2c) - k, "%s%02X", k ? " " : "", a);
  if (!k) snprintf(ds_i2c, sizeof ds_i2c, "trống");
}

static bool do_chip() {
  if (co(0x55)) { loai = ST; addr = 0x55; }
  else if (co(0x38)) { loai = FT; addr = 0x38; }
  else if (co(0x5D)) { loai = GT; addr = 0x5D; }
  else if (co(0x14)) { loai = GT; addr = 0x14; }
  return loai != KHONG;
}

bool cam_ung_bat_dau() {
  pinMode(TP_INT, INPUT_PULLUP);
  pinMode(TP_RST, OUTPUT);
  digitalWrite(TP_RST, HIGH); delay(10);
  digitalWrite(TP_RST, LOW);  delay(20);
  digitalWrite(TP_RST, HIGH);
  // Firmware cảm ứng của Sitronix cần vài trăm ms mới trả lời I2C.
  for (int i = 0; i < 10 && !do_chip(); i++) delay(50);
  quet_i2c();
  lan_do_cuoi = millis();
  Serial.printf("[cam-ung] chip=%s i2c=%s\n", cam_ung_chip(), ds_i2c);
  return loai != KHONG;
}

static bool doc_st(int16_t &x, int16_t &y) {
  uint8_t adv;
  if (!doc16(0x0010, &adv, 1)) { so_loi++; return false; }
  adv_cuoi = adv;
  if (!(adv & 0x08)) return false;                       // with_coord
  uint8_t toi_da = 1;
  if (!doc16(0x0009, &toi_da, 1)) { so_loi++; return false; }
  if (toi_da < 1 || toi_da > 10) toi_da = 1;
  uint8_t b[70];
  if (!doc16(0x0014, b, 7 * toi_da)) { so_loi++; return false; }
  for (int i = 0; i < toi_da; i++) {
    const uint8_t *p = b + 7 * i;
    if (!(p[0] & 0x80)) continue;                         // valid
    x = ((p[0] & 0x3F) << 8) | p[1];
    y = (p[2] << 8) | p[3];
    return true;
  }
  return false;
}

bool cam_ung_doc(int16_t &x, int16_t &y) {
  if (loai == KHONG) {
    if (millis() - lan_do_cuoi > 2000) {                  // chưa thấy chip: dò lại, không reset
      lan_do_cuoi = millis();
      if (do_chip()) quet_i2c();
    }
    return false;
  }
  bool cham = false;
  uint8_t b[6];
  if (loai == ST) {
    cham = doc_st(x, y);
  } else if (loai == FT) {
    if (doc8(0x02, b, 5) && (b[0] & 0x0F)) {
      x = ((b[1] & 0x0F) << 8) | b[2];
      y = ((b[3] & 0x0F) << 8) | b[4];
      cham = true;
    }
  } else if (loai == GT) {
    uint8_t st;
    if (doc16(0x814E, &st, 1) && (st & 0x80)) {
      cham = (st & 0x0F) > 0 && doc16(0x8150, b, 4);
      ghi16(0x814E, 0);
      if (cham) { x = b[0] | (b[1] << 8); y = b[2] | (b[3] << 8); }
    }
  }
  if (cham) {
    // Màn dọc gốc 320×480: kẹp lại cho chắc, toạ độ lạ vẫn ra một điểm trên màn.
    if (x < 0) x = 0; if (x > LCD_W - 1) x = LCD_W - 1;
    if (y < 0) y = 0; if (y > LCD_H - 1) y = LCD_H - 1;
    if (x != x_cuoi || y != y_cuoi) so_cham++;
    x_cuoi = x; y_cuoi = y;
  }
  return cham;
}

const char *cam_ung_chip() { return loai == ST ? "ST77922" : loai == FT ? "FT6x36" : loai == GT ? "GT911" : "không thấy"; }

const char *cam_ung_chan() {
  if (loai == KHONG)
    snprintf(chan, sizeof chan, "Không thấy chip cảm ứng · I2C %s", ds_i2c);
  else
    snprintf(chan, sizeof chan, "%s · %lu chạm · %d,%d · lỗi %lu",
             cam_ung_chip(), (unsigned long)so_cham, x_cuoi, y_cuoi, (unsigned long)so_loi);
  return chan;
}
