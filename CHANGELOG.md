# Changelog — deskbot (firmware màn hình tiền về ở Studio)

Nguồn sự thật cho việc đang làm và lịch sử, giống sidebot/matebot. Mỗi phiên làm việc: đọc `[Unreleased]`
trước; ra bản thì chuyển mục đã xong xuống một mục `## [x.y.z] — ngày`. Không sửa lại mục cũ.

## [Unreleased]

### Việc cần làm
- **Scene đèn** (như Good Night / Time's Up bên Apple Home): bo không đọc được scene của Apple Home → nếu cần thì làm scene riêng trên bo (đặt ở trang /den).
- **Màn chờ tự thiết kế kiểu Widgy**: layout JSON (lớp + nguồn dữ liệu) do sidebot phục vụ, bo vẽ bằng LVGL; bước 1 đọc JSON viết tay, bước 2 (2.1) trình sửa trên web xem trước 480×320.
- **Cảm biến nhiệt độ/độ ẩm + máy hút ẩm** (ý tưởng 01/12, chưa chốt mua): SHT40 qua cổng I2C (cáp 4 chân kèm hộp), hiện ở màn chờ, nhắc khi >70%; máy hút ẩm Studio không có Wi-Fi → ổ cắm thông minh Wi-Fi (chỉ được nếu máy tự chạy lại khi có điện — cần thử rút/cắm) hoặc mắt hồng ngoại.
- **Claude Usage trên deskbot** (chờ): Nhật Ánh chỉ dùng gói claude.ai, chưa có API chính thức đọc giới hạn gói; KHÔNG dùng cookie đăng nhập. Làm khi Anthropic có API.
- **Bộ icon thời tiết đúng Widgy**: cần ảnh chụp màn Widgy gốc nếu muốn khớp từng icon.

### Chờ kiểm trên máy thật
- 3.2.0 (cần sidebot + matebot bản 28/12 deploy trước): mở deskbot.local/may-in, nhập mã PIN, điền IP máy tem `192.168.1.32`, bấm "Lưu và in thử" → máy in một tờ "DESKBOT IN THU" + giờ; dưới màn chính hiện "Đã in thử". Rồi lên một vận đơn thật → trong ~5 giây máy in nhãn Đình, màn báo "Đã in tem DH…". Tắt máy in rồi lên vận đơn → màn báo "Chưa in được tem…", 3 lần hỏng thì #bot-status có thẻ 🖨️.
- 3.1.2: Cài đặt › Wi-Fi › `[ qr setup ]` → vào trang 192.168.4.1: ô mật khẩu Wi-Fi và token để TRỐNG (ghi "Đã lưu — để trống nếu giữ nguyên"), xem nguồn trang cũng không thấy token. Bấm Lưu luôn không sửa gì → bo khởi động lại và vẫn vào Wi-Fi, vẫn hiện tiền về. Thử sửa ô server rồi Lưu mà để trống token → báo "Thiếu token".
- 3.1.0: ở deskbot.local/den đặt 2 bóng Office Light CÙNG tên + CÙNG phòng → màn Đèn còn một ô "Office Light · 2 bóng", chạm bật/tắt cả hai, giữ lâu chỉnh cả hai; trong màn chỉnh chạm "Bóng 1" chỉ bật/tắt bóng đó (giữ lâu = bóng đó nháy). Window Light (Nhật Ánh đã bật LAN Control 05/12): mở app Đèn bấm "Dò lại"; vẫn không ra thì nhập IP của bóng ở ô "Thiếu đèn?" rồi Lưu → ô hiện "đang bật/tắt" là nối được. Ô "xoá" cạnh mỗi đèn bỏ đèn nhập nhầm.
- 3.0.0 (cần sidebot #335 + matebot #424 deploy trước): lập một đơn chuyển khoản ở /quay hoặc `/order` (Studio) → deskbot bật màn QR trong ~4 giây; quét bằng app ngân hàng ra đúng tài khoản / số tiền / nội dung = mã đơn; tiền về → "Đã nhận tiền" + ting, 6 giây sau về màn chính. Đơn quỹ Như: QR không logo, ghi tên Như; Như bấm xác nhận → "Đã nhận". Đơn tiền mặt: số tiền to. Huỷ đơn → màn tự tắt (≤ 20 giây nếu huỷ trên Discord). Nút "Đóng" tắt hẳn đơn đó. Cài đặt › Quầy: ngày hội chợ thấy tên hội chợ, chọn nó thì đơn Studio không hiện; hết ngày tự về Studio. Cài đặt cuộn được tới "Hệ thống".
- Đã kiểm xong 3.1.1 (10/12/2026): bo chạy liền 10h50 không tự reset, RAM trong đứng yên (~84 → 77 KB); lần khởi động 22:03 có ghi "mất điện" đúng lúc Nhật Ánh rút nguồn. Lần sau nếu còn reset: đọc `kd=`/`truoc=` trên log Render trước.
- Đã kiểm xong (Nhật Ánh 04/12/2026): toàn bộ mục 2.0.4 → 2.9.0 (app Lịch, bấm số một ký tự, app Đèn đứng yên, không còn báo watchdog, thẻ tiền ra, chấm Hệ thống, đèn theo phòng, Wi-Fi…).

### Ghi chú kỹ thuật (đừng đổi)
- Tự in nhãn (3.2.0): IP máy tem ở NVS `manhinh` khoá `may_in`; task tiền về đọc qua `may_in_ip()` (mutex), không đọc thẳng `cai_dat.may_in`. Lệnh in tải bằng CHÍNH phiên TLS của tiền về, vào PSRAM; gửi máy in là TCP thường (không cần `tls_khoa`), giữ kết nối 2 s sau khi gửi hết. Đừng dò cả mạng tìm cổng 9100: máy Brother MFC_L2700DW ở Studio cũng nghe cổng đó.
- Đèn Yeelight chỉ điều khiển được khi deskbot và đèn CÙNG mạng LAN (SSDP multicast + TCP 55443); khác Wi-Fi thì phải chuyển deskbot (Cài đặt › Wi-Fi). Đèn giới hạn ~60 lệnh/phút: thanh sáng gửi ≤ 2,5 lệnh/giây.
- NVS `manhinh`: `ssid`/`pass` vẫn là mạng đang dùng; danh sách Wi-Fi ở `w0..w3`/`k0..k3`; đèn ở `den_ds` (id, ip, phòng, có màu, có ct, tên; tách bằng tab) + `den_phong` (mỗi dòng một phòng) từ 2.5.0; khoá `den_ip`/`den_mau`/`den_ct` của 2.2.0 bỏ. Tên phòng/đèn trong Apple Home nằm ở iCloud, bo không đọc được — đặt lại ở deskbot.local/den.
- Đường dẫn `/man-hinh/tien-ve` + header `X-Man-Hinh-Token` (sidebot) và ngăn NVS `manhinh` giữ tên cũ có chủ ý: đổi thì bo mất kết nối / quên cài đặt.
- Bấm "Huỷ, giữ Wi-Fi cũ" ở màn cài Wi-Fi = khởi động lại có chủ ý (tắt Wi-Fi riêng deskbot-XXXX).
- Task mạng chạy CPU1. Watchdog của Arduino-ESP32 3.x/4.x canh IDLE CẢ HAI lõi (ghi chú cũ "chỉ IDLE0" sai); từ 2.7.1 bo tự bỏ IDLE1 khỏi watchdog lúc khởi động vì `Stream::timedRead()` (HTTPClient đọc header/chunk) quay bận không nhường CPU tới hết timeout — thay bằng `tien_ve_nhip()`: task tiền về đứng > 2 phút thì loop() khởi động lại bo; bộ đệm VÀ mọi cấp phát của LVGL nằm PSRAM (`src/lv_bo_nho.c`, từ 2.1.1) — Mbed TLS cần RAM trong; thêm màn LVGL bằng malloc thường từng làm bo mất kết nối (2.1.0).
- App Quỹ/Đơn hàng/Hoá đơn hỏi `/man-hinh/app/<ten>` bằng CHÍNH task + kết nối TLS của tiền về (không mở phiên TLS thứ hai); dữ liệu app là mảng char trong PSRAM, JsonDocument cấp phát PSRAM. Mã PIN Quỹ chỉ kiểm ở sidebot (repo công khai), bo không lưu mã vào flash: chỉ giữ trong RAM 2 phút kể từ lần dùng cuối (2.4.0).

## [3.2.0] — 28/12/2026
### Added — tự in nhãn vận đơn ra máy tem WiFi
- Nhật Ánh: lên vận đơn xong thì tự in tem. Máy Xprinter XP-D465B ở Studio vào Wi-Fi, nghe lệnh TSPL ở cổng 9100. Bo đã đặt IP máy in thì hỏi tiền về kèm `&in=1`; sidebot trả khoá `in` → bo tải `GET /man-hinh/in/<id>` (lệnh in dựng sẵn) → chép sang `<ip>:9100` → báo `POST /man-hinh/in/<id>/xong`. In xong / hỏng hiện một dòng dưới màn chính (`gd_toast`).
- Trang mới `deskbot.local/may-in` (mã PIN như /den): ô IP máy tem (trống = tắt), nút "Lưu và in thử". IP KHÔNG nằm trong firmware.
- Code: `src/may_in.cpp`, phần in trong `src/tien_ve.cpp`.

## [3.1.2] — 12/12/2026

- **Trang cài đặt không còn lộ token và mật khẩu Wi-Fi** (Nhật Ánh 12/12 hỏi rủi ro nếu mất deskbot). Trang 192.168.4.1 mở được từ Cài đặt › Wi-Fi › `[ qr setup ]` mà không cần mã, và trước đây điền sẵn token + mật khẩu Wi-Fi vào HTML — ai đứng trước màn cũng đọc được. Giờ hai ô đó luôn trống, để trống = giữ cái đã lưu.
- **Đổi địa chỉ server thì bắt nhập lại token**: không thì người đứng trước màn trỏ bo về server của họ là bo tự gửi token sang.
- Còn lại (chấp nhận): NVS không mã hoá, cắm USB vẫn đọc được bộ nhớ. Bật flash encryption/secure boot là đốt eFuse không đảo được và OTA phải ký — không làm. Mất máy: đổi `MAN_HINH_TOKEN` + `MAN_HINH_PIN` trên Render, đổi mật khẩu Wi-Fi Studio; không cần nạp lại firmware (token nằm trong NVS).

## [3.1.1] — 08/12/2026

- **Tìm nguyên nhân bo tự reset vài tiếng một lần** (Nhật Ánh 08/12). Log Render 08/12: bo hỏi đều 4 giây tới 16:52:16 rồi im 48 giây, 16:53:04 hỏi lại + nghỉ 15 giây (lượt hỏi bản mới lúc bật) → bo khởi động lại thật, nhưng KHÔNG phải ngưỡng "tiền về đứng > 2 phút" (chỉ im ~30 giây trước khi khởi động). Bản cũ chỉ ghi lý do khi crash/watchdog/sụt nguồn; mất điện, cổng USB reset, nút EN… thì Hệ thống im lặng.
- Giờ **lý do nào cũng ghi** ở dòng Cập nhật (Cài đặt › Hệ thống), kèm **thời gian đã chạy + RAM trong thấp nhất** của lần trước (RAM RTC, ghi mỗi 10 giây; mất điện thì không có). Core dump đọc xong thì xoá để lần sau không lẫn dump cũ.
- **Chẩn đoán gửi kèm lượt hỏi tiền về**: `&kd=<mã esp_reset_reason>&truoc=<phút chạy lần trước>&cd=<task/pc/bt nếu crash>&up=&ram=&ramn=&lon=&ps=&st=` — sidebot bỏ qua, log truy cập Render ghi lại, đọc được mà không cần cầm bo.
- Bắt tay TLS tối đa 20 giây (hỏi tiền về) / 30 giây (GitHub) thay vì 120 giây mặc định — một lần bắt tay kẹt không còn vượt ngưỡng 2 phút làm bo tự khởi động lại.

## [3.1.0] — 05/12/2026

- **Gộp bóng thành một đèn** (Nhật Ánh 05/12: *"thực tế là có 7 đèn. Cụm Office light kia đang là 2 bóng"*). Đèn cùng phòng + cùng tên (không phân biệt hoa thường) hiện thành MỘT ô như Apple Home ("2 bóng · 80%"); chạm/giữ lâu/thanh sáng/màu/Nháy tác động mọi bóng đang nối trong nhóm. Màn chỉnh của nhóm có nút **"Bóng 1 / Bóng 2…"** (tối đa 4) dưới nút nguồn: chạm bật/tắt riêng bóng đó, giữ lâu cho riêng bóng đó nháy (*"có lúc cần gộp để bật cả 2 hoặc bật 1 trong 2 bóng"*); ô ngoài danh sách hiện "1/2 bóng · 80%". Không thêm khoá NVS: nhóm suy ra từ tên + phòng.
- **Tìm đèn kỹ hơn** (*"deskbot đang không tìm được bóng Windows light"*): dò SSDP 5 lượt / 5 giây (trước 3 lượt / 3,5 giây) và nghe luôn nhóm multicast 239.255.255.250:1982 trong lúc app/trang mở để bắt "NOTIFY" đèn tự báo. Trang /den thêm ô **nhập IP đèn** (id tạm `ip:<IP>`, coi như có màu + ct; khi đèn tự báo SSDP thì nhận id thật) và ô **xoá** từng đèn (xoá làm trong task đèn vì tcp[]/lenh[] theo chỉ số).

## [3.0.0] — 04/12/2026

- **Màn QR thanh toán tại quầy** (Nhật Ánh 04/12: *"build tính năng làm màn hình phụ hiện QR khi khách mua hàng tại quầy"*, mang deskbot ra cả hội chợ). Lập đơn ở /quay hoặc `/order` → deskbot tự bật màn quay về phía khách (`src/man_qr.cpp`): QR VietQR bo tự vẽ từ payload sidebot gửi (mức sửa lỗi H, logo 庭 giữa mã khi là TK công ty — cùng logo QR trên Discord, `src/logo_qr.c` sinh bằng `scripts/logo_qr.py`) + số tiền + mã đơn + tài khoản nhận; đơn tiền mặt chỉ hiện số tiền thật to; tiền về → ✓ xanh "Đã nhận tiền" 6 giây. Đếm ngược 15 phút rồi tự tắt, nút "Đóng". Cùng QR với Discord / trang quầy — khách quét chỗ nào cũng một đơn.
- **Cài đặt › Quầy**: Studio hoặc hội chợ đang mở (danh sách do sidebot gửi trong `/man-hinh/tien-ve?quay=`), lưu NVS khoá `quay`. Nhóm Cài đặt 7 hàng nên cuộn dọc; Xoay màn hình xuống dưới Wi-Fi.
- Màn QR mở thì app đang mở (Quỹ, Đèn…) đóng trước — app tự đóng sau 2 phút không chạm sẽ kéo màn chính đè mất QR. Đang ở màn chọn Wi-Fi thì không chen ngang. Màn chính không kéo màn QR về (`gd_cap_nhat`).
- Ting khi "đã nhận" chỉ kêu nếu tiền chưa kêu trong 10 giây (đơn MB Casso kêu cùng lượt; quỹ Như / tiền mặt thì chưa).
- Bản 3.0 vì `FW_SO` giữ 3 chữ số (2.10.0 sẽ thành 2100).

## [2.9.0] — 03/12/2026

- **App Lịch** (ô "Lịch" trên lưới trước chỉ báo "sắp có"). Dùng màn danh sách chung như Kho/Quỹ, sidebot app `lich`: Notion Calendar không có API cho bot, nên sidebot đọc thẳng các bảng Notion Calendar đang hiện — họp (DC_Meetings, matebot `/meeting`), hạn task chưa xong (DC_Tasks), hạn dự án (cuối khoảng `Date` của DC_Projects), hội chợ (DC_Events). 4 ô: Hôm nay · Họp tiếp theo · 7 ngày tới · Task trễ hạn; danh sách: "Quá hạn" (5 task trễ gần nhất) rồi từng ngày ("Hôm nay · Thứ Năm, 03/12", "Ngày mai · …"), việc cả ngày trước rồi theo giờ; họp đang diễn ra xanh "Đang họp", họp đã xong xám. Không bị đẩy về màn chính (app danh sách đã được loại trừ từ trước).

## [2.8.1] — 03/12/2026

- **Sửa bấm một lần ra hai ký tự** (Nhật Ánh 03/12: "ấn nút 0 thì thành 00, 55"). Chip cảm ứng thỉnh thoảng trả một lượt "không chạm" giữa lúc ngón tay vẫn đè → LVGL hiểu là nhả rồi chạm lại. `doc_cham` (src/main.cpp) giờ chỉ coi là nhả khi không thấy chạm liên tục 70 ms. Bàn phím Wi-Fi tắt lặp phím khi giữ lâu (trừ "del").

## [2.8.0] — 02/12/2026

- **Sửa app Đèn tự về màn chính sau ~4 giây**: mỗi lần có số tiền về mới (4 giây/lần), `gd_cap_nhat` kéo màn về màn chính nếu không phải màn chính/Cài đặt/màn chờ/app danh sách — quên app Đèn (2.2.0–2.7.1). Giờ bỏ qua cả app Đèn và màn chọn Wi-Fi.
- **Chọn Wi-Fi ngay trên màn, kiểu terminal** (`src/chon_wifi.cpp`): dò mạng xung quanh, mạng đã lưu có dấu `*` và lên đầu; chạm mạng đã lưu là vào luôn, mạng mới thì gõ mật khẩu bằng bàn phím đen/trắng trên màn (≥ 8 ký tự), lưu vào danh sách rồi khởi động lại. Mở từ: chạm màn vào Wi-Fi, Cài đặt › Wi-Fi › "Dò và thêm Wi-Fi khác…", hoặc tự mở khi không vào được mạng nào. Nút `[ qr setup ]` vẫn mở trang 192.168.4.1 (đổi token / server).
- **Lúc mở máy dò trước rồi vào mạng đã lưu có sóng mạnh nhất** (văn phòng ↔ nhà không phải chờ 25 giây thử mạng kia); không thấy mạng đã lưu nào thì mở màn chọn Wi-Fi. Màn "Đang chuyển Wi-Fi" giờ cũng là terminal.
- Ảnh xem trước: project files `man-hinh-tien-ve/deskbot-2.8.0-chon-wifi.png`, repo `xem-truoc/chon-wifi*.png`.

## [2.7.1] — 02/12/2026

- **Sửa bo bị watchdog khởi động lại** (Nhật Ánh 02/12, bản 2.6.0: "lần trước bo vừa treo (watchdog) · task tien_ve pc 400559dd"). Giải mã: pc nằm trong ROM `_xtos_set_intlevel`, chỉ được gọi từ `xTaskGetCurrentTaskHandle`/`xPortInIsrContext` (khoá mutex của lwIP/Mbed TLS) → task `tien_ve` đang quay một vòng đọc mạng không nghỉ. Thủ phạm: `HTTPClient` đọc dòng header / dòng độ dài chunk bằng `Stream::readStringUntil()` → `timedRead()` lặp `read()` KHÔNG nhường CPU tới hết timeout (8 s tiền về, 15 s app). Wi-Fi yếu (−66 dBm) làm một gói đến dở là CPU1 bận liền > 5 s, IDLE1 không được chạy, watchdog bắn. Trước giờ tưởng watchdog chỉ canh IDLE0 (đúng với Arduino-ESP32 2.x), nhưng 3.x/4.x canh cả IDLE1.
- Cách sửa: lúc khởi động bỏ IDLE1 khỏi watchdog (`disableCore1WDT()`); thay vào đó loop() theo dõi nhịp task tiền về, đứng thật > 2 phút thì tự khởi động lại và lần sau Hệ thống ghi "tự khởi động lại: mạng tiền về đứng > 2 phút".
- Hệ thống ghi rõ loại watchdog (ngắt / task) và **cả backtrace** của core dump, không chỉ task + pc, để lần sau giải mã được ngay hàm gây treo.

## [2.7.0] — 02/12/2026

- **Màn chi tiết khoản kiểu mới** (Nhật Ánh chọn phương án A một nền, 02/12; các phương án ở project files `man-hinh-tien-ve/de-xuat-chi-tiet/`). Một thẻ trắng, vạch dọc chia: cột trái 2/3 = số tiền lớn (đỏ gạch chi / xanh về, có "+"), giờ · ngày giao dịch, người nhận/gửi (đậm), nội dung chuyển khoản đầy đủ (tới 3 dòng), dòng sổ Notion ghim đáy ("Chưa ghi sổ" màu cam); cột phải 1/3 = **Quỹ** trước, rồi Mục, Nhân sự, Đối tác, Dự án, Đơn hàng, Giấy tờ, **Hoá đơn chỉ khi đã gắn**, dòng phụ (phí), ghi chú — mục trống thì ẩn. Sidebot gửi `kieu: "chi_tiet"` + cờ `cot/dai/day/dam` mỗi dòng (`src/man_app.cpp` → `ve_ct`); bản cũ vẫn vẽ được dạng danh sách.
- **Thẻ "Tiền về hôm nay"**: số tổng cách tiêu đề thêm 6 px (tiêu đề y 16, tổng 40, dòng lượt 76, danh sách từ 102, bước 27 px).
- **Thứ tự thẻ** (sidebot cùng ngày): xếp theo GIỜ GIAO DỊCH của ngân hàng, mới nhất trên đầu; khoản nạp lại sau khi sidebot deploy giữ giờ ghi sổ thay vì dồn xuống cuối không giờ.
- Ảnh xem trước: project files `man-hinh-tien-ve/deskbot-2.7.0-chi-tiet-khoan.png`, repo `xem-truoc/chi-tiet-khoan-chi.png`, `xem-truoc/chi-tiet-tien-ve.png`.

## [2.6.0] — 01/12/2026

- **Sức khoẻ hệ thống** (Nhật Ánh 01/12: xem tình trạng bot / website / PR trên deskbot, bản gọn, không đọc log). **Chấm trạng thái góc trái thanh trên**: viên trắng nhỏ, chấm xanh "Hệ thống ổn" / cam / đỏ kèm mục tệ nhất ("Matebot: Không phản hồi", "CI đỏ · sidebot" …). Sidebot gửi sẵn trong lượt hỏi tiền về (`he_thong`), bo không mở thêm request; sidebot cũ không gửi thì chấm ẩn.
- **Chạm chấm = app Hệ thống** (màn danh sách chung, sidebot `he-thong`): 4 ô Matebot · Sidebot · Website · Shop, rồi Dịch vụ (bản đang chạy, chạy từ mấy giờ, deploy Vercel gần nhất), Cần xem (lỗi 24 giờ, CI đỏ, deploy lỗi), PR đang mở, vừa merge 48 giờ. Không thêm ô vào lưới app (lưới 3×3 đã đầy).
- Ảnh xem trước: project files `man-hinh-tien-ve/deskbot-2.6.0-he-thong.png`, repo `xem-truoc/man-chinh-he-thong*.png`, `xem-truoc/app-he-thong*.png`.

## [2.5.0] — 01/12/2026

- **App Đèn nhiều đèn, chia phòng kiểu Apple Home** (Studio có 6 đèn Yeelight, 4 phòng): mỗi phòng một mục có nút "Tắt hết / Bật hết", mỗi đèn một ô (sáng = ô trắng bóng vàng + %, tắt = ô sẫm, mất kết nối = xám nhạt). Chạm ô = bật/tắt, giữ lâu = màn chỉnh một đèn (màn của 2.2.0, thêm "Nháy để tìm đèn này"). Dò SSDP không chặn, gom mọi đèn trả lời (tối đa 12); mỗi đèn một kết nối TCP riêng, đèn mất điện thử lại sau 8 giây; IP đổi thì tự nối IP mới.
- **Trang deskbot.local/den** (mã 4 số như Chụp màn): danh sách phòng (mỗi dòng một phòng, theo thứ tự hiện) + tên và phòng từng đèn + nút Nháy (đèn tắt thì bật nháy rồi tắt lại). Mở trang là task đèn chạy 3 phút dù app Đèn đang đóng.
- Ảnh xem trước: project files `man-hinh-tien-ve/deskbot-2.5.0-den-theo-phong.png`, repo `xem-truoc/den-phong*.png`, `xem-truoc/den-chinh-mot-den.png`.

## [2.4.0] — 01/12/2026

- **Chạm một khoản trên thẻ "Tiền về hôm nay" để xem chi tiết từ Notion** (Nhật Ánh 01/12). Mỗi dòng có vùng chạm (nhấn thì xám nhạt) → màn khoá mã 4 số (cùng mã Quỹ) → màn chi tiết dùng lại màn danh sách app: tiêu đề "Khoản chi" / "Tiền về", 3 ô Số tiền · Quỹ · Lúc, rồi dòng sổ, Mục, Nhân sự, Đối tác/NCC, Dự án, Đơn hàng, Giấy tờ, hoá đơn đầu vào (Có / Chưa có), ghi chú, người nhận/gửi, nội dung CK gốc. Sidebot `GET /man-hinh/app/gd-<id Casso>`; JSON tiền về có thêm `id` mỗi khoản.
- **Mã đúng nhớ 2 phút** kể từ lần dùng cuối (cả Quỹ): xem vài khoản liền không phải nhập lại. Sai mã hoặc quá 2 phút thì quên; vẫn chỉ kiểm ở sidebot, bo không lưu vào bộ nhớ flash.
- Tên app trong lượt hỏi dài tới 39 ký tự (trước 11) để chứa `gd-<id>`.
- Ảnh xem trước: project files `man-hinh-tien-ve/deskbot-2.4.0-chi-tiet-khoan.png`, repo `xem-truoc/khoa-chi-tiet.png`, `xem-truoc/chi-tiet-khoan-chi.png`.

## [2.3.0] — 01/12/2026

- **Báo cả tiền ra** (Nhật Ánh 01/12: *"deskbot sẽ báo cả tiền ra nữa"*). Bo hỏi `/man-hinh/tien-ve?ra=1` (sidebot cùng ngày): khoản ra có `so_tien` âm, kèm `tong_ra_hom_nay`. Trên thẻ "Tiền về hôm nay": dòng tiền ra hiện **"−1.200.000đ" màu đỏ gạch dịu** `#B5483B` (tiền vào vẫn xanh, nội bộ vẫn xám), tên = bên nhận; dòng mới vẫn nền xám mờ dần như tiền vào; tổng lớn VẪN chỉ là tiền vào, dòng dưới đổi thành "N lượt · đã chi …đ" khi hôm nay có chi. Màn chờ: chip góc phải hiện khoản mới nhất cả vào lẫn ra, chấm đỏ gạch thay chấm xanh khi là tiền ra.
- **Tiếng riêng cho tiền ra**: hai nốt mềm đi XUỐNG (E6 → A5), nhỏ và ngắn hơn ting (tối đa 2 lần mỗi lượt), phát sau ting nếu cùng lúc có cả vào lẫn ra; tắt tiếng thì cũng im. Chuyển quỹ nội bộ đi ra không kêu.
- Ảnh xem trước: project files `man-hinh-tien-ve/deskbot-2.3.0-tien-ra.png`, repo `xem-truoc/man-chinh-tien-ra.png`, `xem-truoc/man-cho-tien-ra.png`.

## [2.2.0] — 01/12/2026

- **App Đèn** (ô Đèn trên lưới, trước báo "sắp có"): điều khiển đèn Yeelight qua LAN Control, không token, không cloud (`src/den.cpp`, `src/man_den.cpp`). Bo tự dò đèn bằng SSDP, nhớ IP; dò hỏng (router chặn multicast) thì thử IP lần trước, 2 lần không nối được thì dò lại. Màn: nút nguồn lớn (bật = tô màu ánh đèn + quầng sáng), thanh độ sáng, 4 ánh sáng trắng (Ấm 2700K / Dịu 3500K / Tự nhiên 4500K / Trắng 6000K), 5 màu (chỉ hiện với đèn có màu). Đổi đèn bằng điện thoại thì màn cập nhật theo (đèn tự báo "props"). Task mạng riêng chỉ dựng lần đầu mở app; đóng app là ngắt kết nối; 2 phút không chạm thì về màn chính.
- **Nhiều Wi-Fi đã lưu** (tối đa 4): Cài đặt › Wi-Fi giờ là danh sách mạng — chạm mạng khác để chuyển (bo khởi động lại), "Xoá" mạng không dùng, "Thêm Wi-Fi khác…" mở trang cài đặt như cũ (mạng mới vào danh sách). Lúc mở máy không vào được mạng chính trong 25 giây thì tự thử lần lượt các mạng đã lưu; vào được mạng nào thì lần sau thử mạng đó trước. Bản cũ chỉ có một mạng: tự đưa vào danh sách.
- Ảnh xem trước: project files `man-hinh-tien-ve/deskbot-2.2.0-den-wifi.png`, repo `xem-truoc/wifi-da-luu.png`.

## [2.1.2] — 01/12/2026

- Người dùng xác nhận trên bo thật 01/12: OTA từ 2.1.1 lên được; Quỹ (số dư + giao dịch), Đơn hàng, Hoá đơn, Kho chạy đúng.

- **App cập nhật nhanh hơn**: app đang mở hỏi lại mỗi 10 giây (trước 30 giây); sidebot giữ số đơn 10 s / hoá đơn 15 s / quỹ 60 s (sidebot #312). Đơn hoặc hoá đơn mới hiện sau khoảng 20–30 giây.
- **App Kho** (ô cuối lưới app, icon ESSENSE "Stock"): tồn HN / SG, hàng vào / ra 7 ngày, danh sách phiếu kho mới ghi nhất (sidebot `kho`).
- **App Quỹ thêm giao dịch gần đây** dưới số dư từng quỹ (thu / chi / chuyển quỹ, chuyển quỹ gộp "A → B"). Danh sách app chứa tới 30 dòng (trước 15); JSON có `muc: true` = dòng tiêu đề mục, vẽ chữ nhỏ xám.
- **Hỏi bản mới lỗi thì thử lại sau 10 phút** thay vì chờ 6 giờ. 2.1.0 hỏng đúng ở đây: lần hỏi duy nhất lỗi vì thiếu RAM, tắt/mở lại không qua được, phải nạp USB. Đang đứng ở màn Wi-Fi thì in `[fail] ota check` lên màn.

## [2.1.1] — 01/12/2026

- **sửa 2.1.0 đứng ở màn Wi-Fi** ("GET /man-hinh/tien-ve -3" dù sóng -69 dBm, server vẫn sống; log Render: lượt hỏi cuối 08:51). Hai màn app thêm ~130 đối tượng LVGL, malloc thường đặt chúng vào RAM trong → Mbed TLS hết chỗ bắt tay. Giờ mọi cấp phát của LVGL vào PSRAM (`src/lv_bo_nho.c`, `LV_STDLIB_CUSTOM`), màn app chỉ dựng lúc mở lần đầu. Dòng `[fail] server` ở màn Wi-Fi in kèm RAM trong còn trống.

## [2.1.0] — 01/12/2026

- **app Quỹ / Đơn hàng / Hoá đơn** (trước báo "sắp có"). Một màn danh sách chung vẽ từ JSON sidebot `GET /man-hinh/app/<ten>` (sidebot #311): đầu màn "‹ Màn chính" + tiêu đề + "Cập nhật hh:mm", thẻ trắng ≤4 ô số liệu, thẻ danh sách cuộn (dòng 40 px: chính/phụ trái, số tiền/trạng thái màu phải). App mở thì hỏi lại 30 giây/lần; 2 phút không chạm thì về màn chính. Quỹ có **màn khoá mã 4 số** (bàn phím bên phải), mã gửi kèm header `X-Man-Hinh-Pin`, sidebot kiểm (sai 5 lần khoá 5 phút). Font tiêu đề 26 px nay đủ chữ Việt (`font_td_26b`, Inter Bold). Ảnh xem trước: project files `man-hinh-tien-ve/deskbot-2.1.0-app-quy-don-hoa-don.png`.

## [2.0.4] — 01/12/2026

- thanh trên kiểu macOS (Wi-Fi + giờ góc phải, bỏ số phiên bản); Hệ thống chuyển vào Cài đặt (hàng cuối, hiện phiên bản); icon Đèn = HomeKit ESSENSE; tiền về không đổi màu thẻ nữa, dòng mới có nền xám nhạt mờ dần + tổng đếm lên; ảnh chụp màn tên deskbot-….png.

## [2.0.3] — 01/12/2026

- đổi tên trên mạng thành **deskbot** (deskbot.local, Wi-Fi cài đặt "deskbot-XXXX"); thanh trên chỉ còn giờ + phiên bản (trái) và biểu tượng Wi-Fi kiểu iOS (phải), bỏ nút loa/Chờ; Cài đặt có thanh Âm lượng (0 = im lặng, DAC −24…0 dB); app Chụp màn (QR + mã) ra màn chính; màn cài đặt Wi-Fi có nút "Huỷ, giữ Wi-Fi cũ"; bóng icon bo góc (2.0.2 trông như ô vuông).

## [2.0.2] — 01/12/2026

- màn chính kiểu ESSENSE Gray: thẻ "Tiền về hôm nay" (tổng, số lượt, 6 khoản gần nhất) + lưới app 3×3 (icon ESSENSE, `src/icon_app.c` từ `scripts/app_icons.py`) + nút "Chờ" + loa. App Cài đặt = danh sách iOS (độ sáng, âm thanh, xoay, Wi-Fi, cập nhật); app Hệ thống = thông tin + QR chụp màn; app Thời tiết mở màn chờ; Đèn/Quỹ/Lịch/Đơn hàng/Hoá đơn báo "sắp có". Bỏ dock; chạm vào màn chính không còn mở bảng Thông tin.

## [2.0.1] — 01/12/2026

- thời tiết kẹt "đang tải" → HTTP/1.0 (không chunked) + ghi mã lỗi thay chữ "đang tải"; chip: giờ · người gửi/nội dung, 1 dòng có "…" (2.0.0 bị gói dòng nên chỉ thấy số tiền); chấm xanh hạ 1 px.

## [2.0.0] — 01/12/2026

- màn chờ đồng hồ lật (thiết kế ESSENSE/Widgy, chốt 01/12): không chạm 2 phút trên màn chính thì vào, chạm để về; có tiền về vẫn ở màn chờ, chip góc phải đổi + vẫn kêu. Giờ 24h qua NTP (múi +7), dương lịch + âm lịch (`src/am_lich.cpp`, thuật toán Hồ Ngọc Đức, khớp lịch 2024–2029), thời tiết Hà Nội từ Open-Meteo qua HTTP (`src/thoi_tiet.cpp`, 30 phút/lần), icon `src/icon_thoi_tiet.c` (`scripts/icon_thoi_tiet.py`). Màn: `src/man_cho.cpp`.

## [1.9.8] — 01/12/2026

- splash: chỉ logo 庭 ở giữa màn, 2 dòng "deskbot by…" + phiên bản xuống đáy.

## [1.9.7] — 30/11/2026

- mọi màn hệ thống chỉ đen/trắng, font Geist Mono bitmap 1-bit (số 0 gạch chéo); logo 庭 = chữ DotGothic16 của nhóm font Hán footer web ở 16 px phóng ×6, bỏ wordmark; màn vào Wi-Fi kiểu terminal (spinner `| / - \`, thanh 60 s, dhcp/rssi, chờ sidebot), chạm màn để đổi Wi-Fi.

## [1.9.6] — 30/11/2026

- splash lúc khởi động (logo 庭, "deskbot by Dinh Collective Co, Ltd.", phiên bản + giờ build) và màn cập nhật kiểu terminal (đen/trắng, JetBrains Mono, tiếng Anh, in từng bước + thanh `[####....]`), `src/man_he_thong.cpp`. Logo lấy từ `assets/logo/` của repo web (`src/logo_dinh.c`, ảnh A8).

## [1.9.5] — 30/11/2026

- dòng Phiên bản trên bảng Thông tin kèm giờ ra bản (giờ VN, CI nhúng qua `RA_BAN`).

## [1.9.4] — 30/11/2026

- 1.9.3 vẫn bị watchdog (2 lần lúc 22:50, cắm ổ điện). Task `tien_ve` chuyển sang CPU1 (watchdog chỉ canh IDLE của CPU0), ưu tiên 1. Serial in phiên bản lúc khởi động.

## [1.9.3] — 30/11/2026

- sửa bo tự khởi động lại. Log Serial 22:44: watchdog bắn vì task `tien_ve` chiếm CPU0 > 5 giây lúc mở HTTPS mới mỗi 4 giây. Giờ giữ một kết nối (keep-alive), kiểm chứng chỉ bằng bộ CA Mozilla (hết dòng log "Certificate verification was skipped"), task chạy ưu tiên 0 để IDLE0 luôn có lượt. Bảng Thông tin gọn lại cho khỏi đè lên nút.

## [1.9.2] — 30/11/2026

- thanh **Độ sáng** trên bảng Thông tin (10–100%, kéo là đổi, thả tay là lưu). Ban đêm 22:00–7:00 còn 1/4 độ sáng đã chọn (thấp nhất 5%) thay cho 15% cố định.

## [1.9.1] — 30/11/2026

- 1.9 tự khởi động lại vì watchdog lúc 22:26. Bo crash/treo thì dòng "Cập nhật" trên bảng Thông tin kèm tóm tắt core dump (task + địa chỉ lệnh); Release kèm `firmware.elf` để giải mã. Thanh tiến trình % khi tải bản mới. Phiên bản đổi sang 3 chữ số (`FW_SO` 191 = 1.9.1).

## [1.9] — 30/11/2026

- stack của loop() 8 → 16 KB (1.8 có lần bấm "Cập nhật" xong tự khởi động lại). Dòng "Cập nhật" trên bảng Thông tin báo nếu lần khởi động trước là do crash/treo/sụt nguồn. Bản đầu tiên tới bo qua mạng.

## [1.8] — 30/11/2026

- sửa tiếp tự cập nhật: 1.6 báo TLS -141 = Mbed TLS hết RAM trong (nó chỉ cấp phát ở RAM trong, mà 3 bộ đệm màn chiếm ~115 KB). Hai bộ đệm vẽ của LVGL chuyển sang PSRAM, hỏi tiền về và tải bản mới không mở TLS cùng lúc. Lỗi cập nhật ghi kèm RAM trong còn trống. Bo 1.6 vẫn phải nạp 1.8 qua USB.

## [1.7] — 30/11/2026

- không đổi tính năng, chỉ để thử tự cập nhật lần đầu từ 1.6.

## [1.6] — 30/11/2026

- sửa tự cập nhật. 1.4/1.5 hỏi bản mới lỗi kết nối vì chỉ mang 9 chứng chỉ gốc tự chọn, thiếu gốc của máy chủ file GitHub; giờ dùng bộ CA Mozilla có sẵn trong framework. Lỗi cập nhật ghi thêm lý do TLS. **Bo đang chạy 1.4/1.5 phải nạp 1.6 qua USB một lần.**

## [1.5] — 30/11/2026

- bản đầu tiên tới bo qua mạng (thử OTA). Màn chờ ghi mã lỗi khi chưa lấy được dữ liệu (-1 mất Wi-Fi, -2 sai địa chỉ, -3 không kết nối được, -4 dữ liệu hỏng, số dương = mã HTTP). Hỏi bản mới cả khi đã vào Wi-Fi 2 phút mà chưa lấy được dữ liệu.

## [1.4] — 30/11/2026

- tự cập nhật qua mạng từ GitHub Releases (`src/cap_nhat.cpp`, HTTPS kiểm chứng chỉ bằng `src/goc_ca.h`, bỏ ở 1.6). Phiên bản hiện nhỏ ở màn chính. Chụp màn: gõ `dinh-man-hinh.local` + mã 4 số (hoặc quét QR) thay cho link dài; sai 5 lần khoá 1 phút. Mật khẩu Wi-Fi cài đặt và mã chụp màn sinh ngẫu nhiên, lưu trong bo (trước suy từ MAC — repo công khai thì dò được). **Bản cuối cần nạp qua USB**; từ đây cập nhật qua mạng.

## [1.3] — 30/11/2026

- chụp màn qua Wi-Fi (`src/chup_man.cpp`): trên máy cùng Wi-Fi mở `http://dinh-man-hinh.local/?k=<mã>` (link đầy đủ ở bảng Thông tin) → thấy ảnh màn hiện tại, nút "Chụp lại" và "Tải PNG". Mã `k` suy từ MAC. Dòng chẩn đoán cảm ứng chuyển vào bảng Thông tin. Cảm ứng đã chạy trên bo thật (bản 1.2); khoản tiền về thật đầu tiên đã kêu.

## [1.2] — 30/11/2026

- giao diện Notion sáng (nền trắng, tag, callout, chữ Inter) như trang quầy/Studio. Cảm ứng đọc đúng theo driver `esp_lcd_touch_st7123` của Espressif, chờ chip lâu hơn, dò lại mỗi 2 giây; một dòng chẩn đoán nhạt cạnh tag "x lượt" (chip · số lần chạm · toạ độ thô · lỗi I2C) — tạm, bỏ khi cảm ứng đã chạy. Bỏ 4 dải màu thử lúc bật.

## [1.1] — 30/11/2026

- hết sọc màn: QSPI 20 MHz (40 MHz lên sọc), vùng vẽ căn bội số 4. Đã chạy trên bo thật: màn, Wi-Fi, lấy dữ liệu, loa.

## [1.0] — 30/11/2026

- bản đầu.
