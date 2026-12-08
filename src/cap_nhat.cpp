#include "cap_nhat.h"
#include "cau_hinh.h"
#include "tien_ve.h"
#include "giao_dien.h"
#include "man_he_thong.h"
#include "esp_heap_caps.h"
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include "esp_ota_ops.h"

static char loi[128] = "";

// Bộ CA Mozilla dựng sẵn trong framework (ESP-IDF), thay cho goc_ca.h tự chọn: tải bản mới từ
// GitHub đi qua github.com rồi chuyển hướng sang máy chủ file của GitHub, và hai nơi này đổi nhà
// cấp chứng chỉ không báo trước. Bản 1.4/1.5 chỉ mang 9 gốc nên hỏi bản mới lỗi kết nối.
static void dat_ca(NetworkClientSecure &c) { c.useBuiltinCACertBundle(); c.setHandshakeTimeout(30); }

// Ghi kèm lý do TLS (nếu có) để lần sau nhìn màn là biết hỏng ở đâu.
static void ghi_loi(NetworkClientSecure &c, const char *dau, int ma) {
  char tls[64] = "";
  int e = c.lastError(tls, sizeof tls);
  // Kèm RAM trong còn trống / khối lớn nhất (KB): -141 là thiếu RAM cho TLS.
  unsigned kb = heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024;
  unsigned lon = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024;
  if (e) snprintf(loi, sizeof loi, "%s %d (TLS %d) · RAM %u/%u KB", dau, ma, e, kb, lon);
  else snprintf(loi, sizeof loi, "%s %d · RAM %u/%u KB", dau, ma, kb, lon);
}

static KetQuaCapNhat kiem_tra(int &so_moi);
KetQuaCapNhat cap_nhat_kiem_tra(int &so_moi) {
  tls_khoa();
  tien_ve_dong_ket_noi();   // nhả RAM của phiên TLS hỏi tiền về
  KetQuaCapNhat r = kiem_tra(so_moi);
  tls_mo();
  return r;
}

static KetQuaCapNhat kiem_tra(int &so_moi) {
  NetworkClientSecure c;
  dat_ca(c);
  HTTPClient http;
  http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  http.setTimeout(15000);
  if (!http.begin(c, String(OTA_GOC) + "phien-ban.txt")) { snprintf(loi, sizeof loi, "Không mở được kết nối"); return CN_LOI; }
  int ma = http.GET();
  if (ma != 200) {
    ghi_loi(c, "Hỏi phiên bản lỗi", ma);
    http.end();
    return CN_LOI;
  }
  so_moi = http.getString().toInt();
  http.end();
  loi[0] = 0;
  return so_moi > FW_SO ? CN_CO_BAN_MOI : CN_MOI_NHAT;
}

bool cap_nhat_cai() {
  tls_khoa();   // giữ luôn tới lúc khởi động lại; lỗi thì nhả ở cuối
  tien_ve_dong_ket_noi();
  NetworkClientSecure c;
  dat_ca(c);
  httpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  httpUpdate.rebootOnUpdate(false);   // tự khởi động lại sau khi in xong các dòng [ ok ]
  static int d_tai = -1;
  d_tai = term_dong("[ .. ] GET firmware.bin  (tls, github)");
  httpUpdate.onStart([]() { term_sua(d_tai, "[ .. ] GET firmware.bin  -> write"); });
  httpUpdate.onProgress([](int da, int tong) {
    static int cu = -1;
    int pt = tong > 0 ? (int)((int64_t)da * 100 / tong) : 0;
    if (pt != cu) { cu = pt; term_tien_do(da, tong); }
  });
  t_httpUpdate_return r = httpUpdate.update(c, String(OTA_GOC) + "firmware.bin");
  if (r == HTTP_UPDATE_OK) {
    const esp_partition_t *toi = esp_ota_get_boot_partition();
    term_sua(d_tai, "[ ok ] GET firmware.bin");
    term_dong("[ ok ] write %s @ 0x%06x", toi ? toi->label : "ota", toi ? (unsigned)toi->address : 0u);
    term_dong("[ ok ] verify image + set boot slot");
    term_dong("[ >> ] reboot");
    delay(1500);
    ESP.restart();
  }
  if (r == HTTP_UPDATE_FAILED) {
    String m = "Cập nhật lỗi: " + httpUpdate.getLastErrorString();
    ghi_loi(c, m.c_str(), httpUpdate.getLastError());
    term_sua(d_tai, "[fail] GET firmware.bin");
    term_dong("[fail] %d %s", httpUpdate.getLastError(), httpUpdate.getLastErrorString().c_str());
    term_dong("       still on v" PHIEN_BAN ". retry later.");
  }
  else {
    snprintf(loi, sizeof loi, "Không có bản mới để cài");
    term_dong("[ -- ] no new image");
  }
  tls_mo();
  return false;
}

const char *cap_nhat_loi() { return loi; }
