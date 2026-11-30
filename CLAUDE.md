# deskbot — ghi chú cho phiên làm việc

- Đầu phiên: `git pull`, đọc `CHANGELOG.md` → `## [Unreleased]` (việc cần làm, việc chờ kiểm, ghi chú đừng đổi).
- Ra bản: tăng `FW_SO` (3 chữ số, 204 = 2.0.4) **và** `PHIEN_BAN` trong `src/cau_hinh.h`, đẩy `main`; CI build + đăng Release, bo tự cập nhật.
- Cuối phiên: chuyển việc đã xong từ `[Unreleased]` xuống mục phiên bản mới, thêm việc còn dở vào `[Unreleased]`.
- Trả lời bằng tiếng Việt; người dùng là designer, không chạy lệnh — Claude tự làm hết, xem trước giao diện bằng ảnh dựng trên máy.
- Không bao giờ đưa token/địa chỉ server vào repo (repo công khai).
