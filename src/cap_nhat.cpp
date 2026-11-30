#include "cap_nhat.h"
#include "cau_hinh.h"
#include "goc_ca.h"
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>

static char loi[96] = "";

KetQuaCapNhat cap_nhat_kiem_tra(int &so_moi) {
  NetworkClientSecure c;
  c.setCACert(GOC_CA);
  HTTPClient http;
  http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  http.setTimeout(15000);
  if (!http.begin(c, String(OTA_GOC) + "phien-ban.txt")) { snprintf(loi, sizeof loi, "Không mở được kết nối"); return CN_LOI; }
  int ma = http.GET();
  if (ma != 200) {
    snprintf(loi, sizeof loi, "Hỏi phiên bản lỗi %d", ma);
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
  c.setCACert(GOC_CA);
  httpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  httpUpdate.rebootOnUpdate(true);
  t_httpUpdate_return r = httpUpdate.update(c, String(OTA_GOC) + "firmware.bin");
  // Tới được đây là không thành công (thành công thì bo đã khởi động lại).
  if (r == HTTP_UPDATE_FAILED)
    snprintf(loi, sizeof loi, "Cập nhật lỗi %d: %s", httpUpdate.getLastError(), httpUpdate.getLastErrorString().c_str());
  else
    snprintf(loi, sizeof loi, "Không có bản mới để cài");
  return false;
}

const char *cap_nhat_loi() { return loi; }
