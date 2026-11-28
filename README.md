# ZaloSnooze

![ZaloSnooze](docs/assets/banner.vi.png)

[English](README.en.md) · [Bản tải xuống](https://github.com/chu0n/ZaloSnooze/releases) · [Báo lỗi](https://github.com/chu0n/ZaloSnooze/issues)

ZaloSnooze mở Zalo khi bạn đăng nhập Windows, đưa cửa sổ vào khay hệ thống (hoặc giữ thu nhỏ trên thanh tác vụ), rồi tự thoát. Chạy trên Windows 10 và 11, không cần cài thêm runtime.

## Cài đặt

- **Bản Setup:** chạy `ZaloSnooze-<version>-Setup.exe` trong trang tải xuống. Setup chỉ cài cho tài khoản hiện tại và không cần quyền quản trị.
- **Bản portable:** giải nén cả thư mục `Portable-x86.zip` vào nơi có quyền ghi rồi mở `ZaloSnooze.exe`. Đừng chạy trực tiếp trong tệp ZIP.

Chạy lại Setup sẽ cập nhật hoặc sửa bản đang cài tại chỗ và giữ nguyên cài đặt của bạn. Nếu bạn di chuyển bản portable, hãy giữ nguyên cả thư mục và bật lại tự khởi động sau đó. Các gói chưa được ký số nên SmartScreen có thể hỏi một lần.

## Sử dụng

1. Mở ZaloSnooze và bấm **Bật tự khởi động**. Nút này ghi mục khởi động của ứng dụng và cả trạng thái cho phép trong Windows, nên Task Manager và Settings > Startup apps luôn khớp nhau.
2. Nếu Zalo đang tự khởi động cùng Windows, ứng dụng liệt kê các mục đó và hỏi có tắt hay không để chỉ ZaloSnooze khởi động Zalo. Các mục bị tắt được giữ lại nguyên vẹn: **Công cụ → Khôi phục tự khởi động của Zalo** trả chúng về ngay, và gỡ cài đặt cũng làm việc đó.
3. Muốn Zalo nằm trên thanh tác vụ thay vì trong khay hệ thống? Bật ô chọn ngay dưới nút chính.
4. Đóng cửa sổ. Không có gì chạy nền.

Khi đăng nhập mà Windows chưa có Internet, ZaloSnooze đợi có kết nối rồi mới mở Zalo, nên Zalo không tự hiện ra sau đó vài tiếng.

## Cập nhật

ZaloSnooze hỏi GitHub về bản mới theo lịch bạn chọn — mỗi lần mở, hằng ngày hoặc hằng tuần — và **Trợ giúp → Kiểm tra cập nhật** làm ngay khi bạn muốn. Ô chọn dưới nút chính tắt hẳn việc kiểm tra.

Khi có bản mới, ứng dụng tải Setup từ GitHub qua TLS 1.2 trở lên, đối chiếu với mã SHA-256 mà GitHub công bố cho tệp đó, kiểm tra tệp đúng là bộ cài Inno Setup, rồi mới chạy. Bản tải về không qua được bất kỳ bước nào sẽ bị xóa, không bao giờ được chạy.

Bộ cài có thể đặt sẵn hai lựa chọn: "Tự kiểm tra cập nhật" (mặc định bật) và "Zalo mở thu nhỏ trên thanh tác vụ thay vì trong khay hệ thống" (mặc định tắt, tức là dùng khay).

## Giới hạn

Cửa sổ Zalo vẫn có thể lóe lên trước khi ứng dụng kịp xử lý. ZaloSnooze không sửa tệp của Zalo, không chèn mã và không chạy thường trực sau lần đăng nhập đầu tiên, nên các lần kết nối lại hay mở máy sau đó không được theo dõi.

[Hướng dẫn tự build](docs/DEVELOPMENT.md) · [Giấy phép MIT](LICENSE)
