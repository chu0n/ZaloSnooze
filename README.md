# ZaloSnooze

![ZaloSnooze](docs/assets/banner.vi.png)

[English](README.en.md) · [Bản tải xuống](https://github.com/chu0n/ZaloSnooze/releases) · [Báo lỗi](https://github.com/chu0n/ZaloSnooze/issues)

ZaloSnooze mở Zalo khi bạn đăng nhập Windows, đưa cửa sổ vào khay hệ thống hoặc thu nhỏ xuống thanh tác vụ, rồi tự thoát. Ứng dụng hỗ trợ Windows 10 và 11, không cần cài thêm runtime.

## Cài đặt

- **Setup:** Chạy tệp `Setup.exe` có tên ZaloSnooze trong trang tải xuống. Mặc định Setup chỉ cài cho tài khoản hiện tại.
- **Portable:** Giải nén toàn bộ gói `Portable-x86.zip` vào thư mục có quyền ghi, rồi mở `ZaloSnooze.exe`. Không chạy trực tiếp trong tệp ZIP.

Nếu chưa có tệp tải xuống, hãy xem [hướng dẫn tự build](docs/DEVELOPMENT.md). Các gói hiện chưa có chữ ký số.

## Sử dụng

1. Mở ZaloSnooze và chọn **Bật tự khởi động**. Nút này ghi cả mục khởi động của ứng dụng và trạng thái cho phép trong Windows, nên Task Manager và Settings > Startup apps hiển thị cùng một trạng thái.
2. Nếu Zalo đã tự khởi động cùng Windows, ZaloSnooze liệt kê các mục đó và hỏi có tắt hay không, để chỉ ứng dụng này khởi động Zalo. Các mục này không được khôi phục lại sau đó; bạn có thể bật lại trong Zalo hoặc Trình quản lý tác vụ.
3. Nếu muốn giữ nút Zalo trên thanh tác vụ, bật tùy chọn thu nhỏ bên dưới nút chính. Nếu không, ZaloSnooze sẽ đưa Zalo vào khay hệ thống.
4. Đóng cửa sổ cài đặt.

Nếu Windows chưa có Internet khi đăng nhập, ZaloSnooze đợi kết nối đầu tiên rồi mới mở Zalo, nên Zalo không tự hiện ra sau đó. Tắt tự khởi động sẽ hủy việc chờ này.

Nếu Windows đã chặn khởi động, dòng trạng thái sẽ báo và **Công cụ → Startup Windows** mở danh sách cho phép.

**Trợ giúp → Kiểm tra cập nhật** mở trang phát hành trên GitHub. ZaloSnooze không tự kiểm tra, tải xuống hoặc cài đặt bản cập nhật trong nền.

## Giới hạn

Cửa sổ Zalo vẫn có thể lóe lên trước khi ZaloSnooze kịp xử lý. Ứng dụng không sửa tệp Zalo, không chèn mã và không chạy thường trực sau lần khởi động đầu tiên.

[Hướng dẫn tự build](docs/DEVELOPMENT.md) · [Giấy phép MIT](LICENSE)
