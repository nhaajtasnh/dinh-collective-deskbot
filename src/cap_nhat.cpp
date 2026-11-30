#include "cap_nhat.h"
#include "cau_hinh.h"
#include "tien_ve.h"
#include "giao_dien.h"
#include "esp_heap_caps.h"
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>

static char loi[128] = "";

// Bộ CA Mozilla dựng sẵn trong framework (ESP-IDF), thay cho goc_ca.h tự chọn: tải bản mới từ
// GitHub đi qua github.com rồi chuyển hướng sang máy chủ file của GitHub, và hai nơi này đổi nhà
// cấp chứng chỉ không báo trước. Bản 1.4/1.5 chỉ mang 9 gốc nên hỏi bản mới lỗi kết nối.
static void dat_ca(NetworkClientSecure &c) { c.useBuiltinCACertBundle(); }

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
  httpUpdate.rebootOnUpdate(true);
  httpUpdate.onProgress([](int da, int tong) {
    static int cu = -1;
    int pt = tong > 0 ? (int)((int64_t)da * 100 / tong) : 0;
    if (pt / 2 != cu) { cu = pt / 2; gd_tien_do_cap_nhat(pt); }   // vẽ lại mỗi 2%
  });
  t_httpUpdate_return r = httpUpdate.update(c, String(OTA_GOC) + "firmware.bin");
  // Tới được đây là không thành công (thành công thì bo đã khởi động lại).
  if (r == HTTP_UPDATE_FAILED) {
    String m = "Cập nhật lỗi: " + httpUpdate.getLastErrorString();
    ghi_loi(c, m.c_str(), httpUpdate.getLastError());
  }
  else
    snprintf(loi, sizeof loi, "Không có bản mới để cài");
  tls_mo();
  return false;
}

const char *cap_nhat_loi() { return loi; }
