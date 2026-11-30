// Tiếng "ting ting" khi có tiền về.
//
// Codec là ES8311 (firmware demo xiaozhi của hãng dùng Es8311AudioCodec), I2C
// chung 38/39 ở 0x18, MCLK ở IO17; ampli bật bằng IO1 mức thấp. Cấu hình theo
// trình tự driver es8311 của Espressif.
#include "am_thanh.h"
#include "cau_hinh.h"
#include <Wire.h>
#include <ESP_I2S.h>

static I2SClass i2s;
static const int FS = 16000;
static int16_t *mau = nullptr;     // tiếng ting dựng sẵn (stereo)
static size_t mau_n = 0;           // số mẫu stereo
static QueueHandle_t hang;
static const char *codec = "không rõ";

static bool ghi(uint8_t addr, uint8_t reg, uint8_t v) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

static bool co_chip(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

// ES8311, chế độ slave, MCLK = 256·fs = 4.096 MHz, I2S 16-bit, chỉ dùng DAC.
static void es8311_cau_hinh() {
  const uint8_t A = 0x18;
  ghi(A, 0x45, 0x00);
  ghi(A, 0x01, 0x30);
  ghi(A, 0x02, 0x00);
  ghi(A, 0x03, 0x10);
  ghi(A, 0x16, 0x24);
  ghi(A, 0x04, 0x10);
  ghi(A, 0x05, 0x00);
  ghi(A, 0x0B, 0x00);
  ghi(A, 0x0C, 0x00);
  ghi(A, 0x10, 0x1F);
  ghi(A, 0x11, 0x7F);
  ghi(A, 0x00, 0x80);          // slave, bật
  ghi(A, 0x01, 0x3F);          // MCLK từ chân, bật mọi clock
  // Hệ số clock cho 4.096 MHz / 16 kHz (bảng coeff_div của driver es8311)
  ghi(A, 0x02, 0x00);          // pre_div = 1, pre_multi = 1
  ghi(A, 0x05, 0x00);          // adc_div = dac_div = 1
  ghi(A, 0x03, 0x10);          // fs_mode single, adc_osr
  ghi(A, 0x04, 0x20);          // dac_osr
  ghi(A, 0x07, 0x00);          // lrck_h
  ghi(A, 0x08, 0xFF);          // lrck_l
  ghi(A, 0x06, 0x03);          // bclk_div = 4
  ghi(A, 0x09, 0x0C);          // SDP vào: I2S 16-bit
  ghi(A, 0x0A, 0x0C);          // SDP ra:  I2S 16-bit
  ghi(A, 0x0D, 0x01);          // bật nguồn analog
  ghi(A, 0x0E, 0x02);
  ghi(A, 0x12, 0x00);          // bật DAC
  ghi(A, 0x13, 0x10);          // bật đường ra loa
  ghi(A, 0x1C, 0x6A);
  ghi(A, 0x37, 0x08);          // bỏ qua EQ của DAC
  ghi(A, 0x32, 0xB0);          // âm lượng DAC (0xBF = 0 dB) — hơi nhỏ hơn mức tối đa
}

// Hai tiếng chuông kim loại: âm cơ bản + hoạ âm, tắt dần.
static void dung_mau() {
  const float dai = 0.9f;
  mau_n = (size_t)(FS * dai);
  mau = (int16_t *)ps_malloc(mau_n * 2 * sizeof(int16_t));
  if (!mau) { mau_n = 0; return; }
  const float f1 = 1568.0f, f2 = 2093.0f;      // G6, C7
  const float lan2 = 0.18f;                    // tiếng thứ hai sau 180 ms
  for (size_t i = 0; i < mau_n; i++) {
    float t = (float)i / FS, v = 0;
    float e1 = expf(-t * 7.0f);
    v += e1 * (0.6f * sinf(2 * PI * f1 * t) + 0.25f * sinf(2 * PI * f1 * 2.76f * t));
    if (t >= lan2) {
      float t2 = t - lan2, e2 = expf(-t2 * 6.0f);
      v += e2 * (0.6f * sinf(2 * PI * f2 * t2) + 0.2f * sinf(2 * PI * f2 * 2.76f * t2));
    }
    float bat = min(1.0f, t / 0.004f);         // tránh tiếng "bụp" đầu
    int16_t s = (int16_t)(v * bat * 0.45f * 32767);
    mau[2 * i] = s;
    mau[2 * i + 1] = s;
  }
}

static void task(void *) {
  int n;
  for (;;) {
    if (xQueueReceive(hang, &n, portMAX_DELAY) != pdTRUE) continue;
    digitalWrite(PA_EN, LOW);                  // bật ampli
    delay(30);
    for (int k = 0; k < n && mau; k++) i2s.write((uint8_t *)mau, mau_n * 4);
    static int16_t lang[512] = {0};
    i2s.write((uint8_t *)lang, sizeof lang);
    delay(60);
    digitalWrite(PA_EN, HIGH);                 // tắt ampli cho đỡ rè
  }
}

bool am_thanh_bat_dau() {
  pinMode(PA_EN, OUTPUT);
  digitalWrite(PA_EN, HIGH);
  i2s.setPins(I2S_BCLK, I2S_WS, I2S_DOUT, I2S_DIN, I2S_MCLK);
  bool ok_i2s = i2s.begin(I2S_MODE_STD, FS, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
  bool co_es = co_chip(0x18);
  if (co_es) { codec = "ES8311"; es8311_cau_hinh(); }
  dung_mau();
  hang = xQueueCreate(4, sizeof(int));
  xTaskCreatePinnedToCore(task, "ting", 4096, nullptr, 2, nullptr, 0);
  return ok_i2s && co_es;
}

void am_thanh_ting(int so_lan) {
  if (hang) xQueueSend(hang, &so_lan, 0);
}

const char *am_thanh_codec() { return codec; }

void am_thanh_dat_am_luong(int pt) {
  if (pt < 1) pt = 1;
  if (pt > 100) pt = 100;
  ghi(0x18, 0x32, (uint8_t)(0x8F + pt * (0xBF - 0x8F) / 100));   // bước 0,5 dB; 0x8F = −24 dB
}
