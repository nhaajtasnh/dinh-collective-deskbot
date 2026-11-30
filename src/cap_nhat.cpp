#include "cap_nhat.h"
#include "cau_hinh.h"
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
  if (e) snprintf(loi, sizeof loi, "%s %d (TLS %d: %s)", dau, ma, e, tls);
  else snprintf(loi, sizeof loi, "%s %d", dau, ma);
}

KetQuaCapNhat cap_nhat_kiem_tra(int &so_moi) {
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
  NetworkClientSecure c;
  dat_ca(c);
  httpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  httpUpdate.rebootOnUpdate(true);
  t_httpUpdate_return r = httpUpdate.update(c, String(OTA_GOC) + "firmware.bin");
  // Tới được đây là không thành công (thành công thì bo đã khởi động lại).
  if (r == HTTP_UPDATE_FAILED) {
    String m = "Cập nhật lỗi: " + httpUpdate.getLastErrorString();
    ghi_loi(c, m.c_str(), httpUpdate.getLastError());
  }
  else
    snprintf(loi, sizeof loi, "Không có bản mới để cài");
  return false;
}

const char *cap_nhat_loi() { return loi; }
