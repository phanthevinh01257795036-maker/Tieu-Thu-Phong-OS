# Hướng dẫn kỹ thuật Giai đoạn 0

## Mã nguồn và nhánh

Mốc tham chiếu là tag CrossPoint Reader `2.0.0` tại commit `42d58daaabcf469a2e5e1ba871714fb9dcf51d29`. SDK được ghim tại `5e94fe7480f019c89fbf691aef87523eb1b46704`. Tải cả các submodule lồng nhau khi chuẩn bị môi trường.

- `main` là nhánh ổn định của Tiểu Thư Phòng OS.
- `dev` là nhánh tích hợp thay đổi đang phát triển.
- `test` chứa phiên bản đang thử để xác nhận trước khi đưa vào `main`.
- `upstream` là tên máy chủ Git trỏ đến CrossPoint Reader gốc. Khi nâng nền, xem thay đổi nguồn và SDK trên nhánh riêng, rồi kiểm tra biên dịch và hành vi trước khi tích hợp.

## Xem kết quả trên GitHub

Mở tab **Actions** của fork và chọn **Biên dịch X3/X4**. Mỗi lượt chạy gắn với một commit cụ thể. Mở lượt chạy gần nhất để xem bước **Biên dịch firmware** và **Ghi kết quả**. Bản dựng chạy trên GitHub, sử dụng pioarduino 6.1.19, Python 3.13 và cấu hình `gh_release` từ CrossPoint. Tệp `.pio/build/gh_release/firmware.bin` được tạo trong máy build nếu biên dịch thành công. Nhật ký hiển thị dung lượng và SHA-256 để nhận diện chính xác kết quả.

## Kết quả biên dịch mốc 2.0.0

Codex biên dịch thành công mã gốc tại commit `42d58daaabcf469a2e5e1ba871714fb9dcf51d29` với pioarduino 6.1.19 và cấu hình `gh_release`. Công cụ kiểm tra tệp nhận dạng đúng ESP32-C3 và xác nhận checksum nội bộ hợp lệ. Tệp ứng dụng có 5.537.872 byte. PlatformIO báo 84,3% phân vùng ứng dụng. Chỉ số này giúp theo dõi dung lượng khi bổ sung phông chữ và tiện ích.

SHA-256 của bản tự biên dịch trên Codex là `fc680fbb5c145372616d6a0f0f40c8da86ad7a1d5e2dfca5c06105b01df6979c`. Kết quả trên Codex và trên GitHub được ghi theo từng lượt build. [Lượt build trên GitHub](https://github.com/phanthevinh01257795036-maker/Tieu-Thu-Phong-OS/actions/runs/47839180276)

## Phiên bản và GitHub Releases

Dùng tag dạng `ttp-vMAJOR.MINOR.PATCH` riêng cho dự án. Các phiên bản `0.x` dành cho thử nghiệm. Mỗi bản ghi commit, SDK, cấu hình thiết bị, SHA-256, trạng thái thử trên máy và quy trình phục hồi đã xác minh. Lấy commit đã thông qua từ `main`, chuẩn bị bản nháp trên GitHub Releases và duyệt trước khi công bố. Giữ thông báo bản quyền, văn bản giấy phép và mã nguồn tương ứng cho mọi firmware phân phối. Hồ sơ nguồn bao gồm SDK, submodule lồng nhau, các thư viện tải lúc build và bản vá tương ứng. [Thông báo giấy phép upstream](https://github.com/crosspoint-reader/crosspoint-reader/blob/66873570c11085af464adf5c60656d884a543e88/licenses/README.md)

OTA của baseline trỏ đến CrossPoint Reader. Đưa việc đánh giá kênh OTA của fork và khả năng quay lui vào một mốc riêng. [Mã OTA upstream](https://github.com/crosspoint-reader/crosspoint-reader/blob/2.0.0/src/network/OtaUpdater.cpp)

## Sao lưu và phương án phục hồi X4

X4 ESP32-C3 rev 4 của dự án đã kết nối qua USB Serial/JTAG trên Windows. Bootloader ROM phản hồi truy vấn chỉ đọc bằng esptool 5.7.0. Secure Boot và mã hóa flash đều tắt tại thời điểm kiểm tra. Đã chép microSD, gồm dữ liệu ẩn `.crosspoint`, và đối chiếu bản sao. [Tài liệu Espressif về USB Serial/JTAG](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/usb-serial-jtag-console.html)

Bản sao flash nội đủ 16 MiB, được lưu trên Windows. Trình kiểm tra đã đối chiếu SHA-256 với giá trị ghi khi đọc, xác thực ảnh bootloader ESP32-C3, MD5 bảng phân vùng và ảnh ứng dụng ở cả `app0` (`0x10000`) lẫn `app1` (`0x650000`). Giữ bản sao và dấu kiểm tra trong thư mục sao lưu của chủ thiết bị.

- **Nếu bootloader USB vẫn phản hồi**, phương án phục hồi dự kiến dùng ảnh flash 16 MiB của chính chiếc X4 tại địa chỉ nền `0x0`, giữ các thông số trong đầu ảnh và đối chiếu dữ liệu sau khi ghi. Việc ghi và khởi động lại từ bản sao chưa được thử trên máy. [Ảnh gộp và địa chỉ nền trong esptool](https://docs.espressif.com/projects/esptool/en/latest/esp32c3/esptool/basic-commands.html#merge-binaries-for-flashing-merge-bin)
- **Nếu Windows không nhận lại USB**, kiểm tra cáp dữ liệu, cổng USB và khởi động lại theo tài liệu X4. Nếu cổng vẫn vắng mặt, dừng việc cài và liên hệ hỗ trợ Xteink. Hướng dẫn Espressif về chế độ ROM ở mức chip cần được đối chiếu với phần cứng của từng máy. [Khởi động lại trong hướng dẫn CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader/blob/2.0.0/USER_GUIDE.md#power-on--off) · [Hỗ trợ Xteink](https://www.xteink.com/pages/contact-us)
- **Tệp tham chiếu cho bản ứng dụng** là `crosspoint-2.0.0-x3-x4.bin` của CrossPoint, 5.537.104 byte. SHA-256 đã khớp với GitHub là `56d27fec71c6b6ec62a1bcf508cefa80805b4a63ff6eb8793ae754bfb5f8a877`. Esptool nhận dạng ESP32-C3, phiên bản ứng dụng 2.0.0, checksum và hash nội bộ hợp lệ. Tệp ứng dụng này đi theo trình cập nhật nhận ảnh ứng dụng. Việc khôi phục flash đầy đủ sử dụng bản sao 16 MiB của đúng máy. [Bản phát hành CrossPoint 2.0.0](https://github.com/crosspoint-reader/crosspoint-reader/releases/tag/2.0.0)

## Kiểm tra trước khi thử trên máy

1. Ghi model, phiên bản phần cứng, nguồn mua và toàn bộ thông tin từ màn hình phiên bản. Đối chiếu X4 ESP32-C3, X4 Classic/X4C và X4 Pro.
2. Xác nhận máy tính có thể nhận cổng dữ liệu bằng cáp phù hợp. Kiểm tra trạng thái USB và bootloader bằng thao tác chỉ đọc thích hợp với model đó.
3. Xác minh khả năng sao lưu firmware hiện tại và cách khôi phục đúng model, kể cả nếu firmware mới không khởi động. Xác nhận tệp gốc hoặc phương án hỗ trợ chính hãng phù hợp với máy.
4. Sao lưu toàn bộ microSD, kể cả tệp và thư mục ẩn. Kiểm tra bản sao mở được và có đủ dữ liệu tiến độ.
5. Đối chiếu hồ sơ thiết bị, nguồn gốc và checksum của tệp dự kiến thử. Chỉ chuyển sang bước cài khi mọi mục trên có kết quả rõ ràng.

Giai đoạn 0 chỉ kiểm tra mã nguồn và build. Hiệu năng, pin, phông chữ hiển thị và hành vi phần cứng cần được ghi nhận riêng trên máy thật.
