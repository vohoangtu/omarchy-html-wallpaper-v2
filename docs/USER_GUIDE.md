# Hướng dẫn sử dụng & Tùy biến (User Guide)

Tài liệu này hướng dẫn cách cấu hình, sử dụng tính năng tương tác (Interactive Mode), và tùy biến giao diện hình nền HTML.

---

## 1. Điều khiển Chế độ Tương tác (Interactive Controls)

Bạn có thể chuyển đổi giữa **Chế độ Desktop bình thường (chuột xuyên qua)** và **Chế độ Tương tác (click vào web)** bằng 2 cách:

### 1.1. Bằng phím tắt (Khuyên dùng)
- **`SUPER + ALT + W`**: Bật hoặc Tắt nhanh chế độ tương tác. `install.sh` tự thêm phím này vào `~/.config/hypr/bindings.lua`; để tắt, comment dòng đó bằng `--` (cài lại sẽ không thêm nữa).
- Hệ thống sẽ hiển thị thông báo popup trên màn hình:
  - 🔔 *Tương tác: BẬT (Interactive ON)*
  - 🔔 *Tương tác: TẮT (Passthrough)*

### 1.2. Bằng dòng lệnh CLI
```bash
# Lật trạng thái tương tác của màn hình HDMI-A-1:
omarchy-html-wallpaper toggle

# Xem trạng thái hiện tại dạng JSON:
omarchy-html-wallpaper status

# Tải lại cấu hình sau khi sửa file html-backgrounds.json:
omarchy-html-wallpaper reload
```

---

## 2. Cấu hình gán màn hình & Vùng tương tác (`html-backgrounds.json`)

Mở file cấu hình tại: `~/.config/omarchy/html-backgrounds.json`

### 2.1. Cấu hình cơ bản (Tương tác toàn màn hình hoặc Pass-through)
```json
{
  "monitors": {
    "HDMI-A-1": {
      "url": "~/.config/omarchy/wallpapers/hdmi.html",
      "interactive": false,
      "regions": []
    }
  }
}
```
- `interactive`: `true` (mặc định bật tương tác khi khởi động) hoặc `false` (mặc định chuột xuyên qua).
- `regions`: Để `[]` nếu muốn cho phép tương tác trên toàn bộ màn hình khi ở chế độ interactive.

### 2.2. Cấu hình Vùng chọn tương tác (Selective Region Masking)
Nếu bạn chỉ muốn click chuột vào một widget cụ thể (ví dụ: một thẻ đồng hồ ở giữa màn hình từ tọa độ x=700, y=300, rộng=520, cao=380):
```json
{
  "monitors": {
    "HDMI-A-1": {
      "url": "~/.config/omarchy/wallpapers/hdmi.html",
      "interactive": true,
      "regions": [
        {
          "x": 700,
          "y": 300,
          "width": 520,
          "height": 380
        }
      ]
    }
  }
}
```
*Lợi ích*: Khi bật tương tác, chỉ khu vực tọa độ trên mới bắt chuột (click nút, nhập ô text). Toàn bộ vùng màn hình còn lại vẫn là desktop bình thường!

---

## 3. Quản lý dịch vụ với Systemd

| Thao tác | Lệnh thực hiện |
| :--- | :--- |
| **Kiểm tra trạng thái** | `systemctl --user status omarchy-html-wallpaper` |
| **Khởi động lại** | `systemctl --user restart omarchy-html-wallpaper` |
| **Tạm dừng** | `systemctl --user stop omarchy-html-wallpaper` |
| **Xem logs thời gian thực** | `journalctl --user -u omarchy-html-wallpaper -f` |

---

## 4. Đổi giao diện và sắp xếp widget

1. Bấm `SUPER + ALT + E` (hoặc chạy `omarchy-html-wallpaper edit HDMI-A-1`) để mở bảng **Chỉnh sửa** và bật nhận chuột toàn màn hình, kể cả khi màn hình dùng `regions`. Wallpaper không có nút mở bảng.
2. Dùng danh sách **Giao diện** ở đầu bảng để chuyển ngay giữa các bố cục. Trang mẫu có sẵn **Đêm xanh**, **Rừng đêm**, **Hoàng hôn** và **Hệ thống** khi chưa có bố cục đã lưu.
3. Trong bảng **Chỉnh sửa**, bạn có thể tạo bản sao, đổi tên, xóa hoặc chọn bảng màu giao diện. Dùng các ô chọn để thêm hoặc ẩn widget.
4. Kéo tay nắm **⠿** trên widget hoặc dùng phím mũi tên để đặt vị trí. Bấm **Tự sắp xếp** để căn lại các widget theo kích thước màn hình.
5. Bấm lại `SUPER + ALT + E` để đóng bảng và trả chuột về trạng thái trước đó. **Xong** hoặc `Esc` chỉ đóng bảng, wallpaper vẫn nhận chuột; bấm `SUPER + ALT + W` để chuột xuyên qua.

Giao diện đang chọn và các thay đổi được lưu tự động cho từng màn hình dùng trang mẫu `hdmi.html`. Ghi chú được dùng chung giữa các giao diện trên cùng màn hình.

Trong **Chỉnh sửa → Ảnh nền**, bấm **Chọn ảnh…** để lấy ảnh từ máy. Ảnh được lưu cùng giao diện đang chọn và tự hiển thị khi quay lại giao diện đó. Bấm **Bỏ ảnh** để trở về màu nền của giao diện.

Trong **Chỉnh sửa → Hiệu ứng**, chọn màu nền chuyển sắc và chỉnh độ trong suốt của nền, kể cả khi đang dùng ảnh. Bạn có thể bật hoặc tắt đốm sáng và chỉnh màu, số lượng, kích thước, tốc độ và độ trong suốt của chúng. Hiệu ứng được xem trước ngay và tự lưu theo từng giao diện. **Đặt lại hiệu ứng** khôi phục giá trị mặc định của bảng màu đang chọn.

Bấm một ô màu hoặc nhập mã hex gồm sáu ký tự, chẳng hạn `#FF74C8`. Chọn ô **Theo bảng màu giao diện** để lấy lại màu từ bảng màu đang dùng.

Dùng **Quầng sáng** để chỉnh ánh sáng quanh mỗi đốm và **Nhấp nháy** để chỉnh mức độ sáng tối lệch pha giữa các đốm. Kéo riêng từng thanh về 0% để tắt hiệu ứng đó.

Chạy lại `./install.sh` để cập nhật trang mẫu có sẵn. Trình cài đặt nhận diện bản mẫu gốc theo checksum và giữ các tệp HTML đã được chỉnh sửa thủ công.

## 5. Theo dõi tình trạng máy tính

Chọn **Hệ thống** trên bản cài mới hoặc mở **Chỉnh sửa** trong một bố cục đã lưu rồi bật widget **Hệ thống**. Widget này gộp cả bốn chỉ số:

- **CPU** hiển thị mức sử dụng tổng của các lõi.
- **RAM** hiển thị dung lượng đã dùng và tổng dung lượng.
- **Ổ đĩa /** hiển thị dung lượng đã dùng trên phân vùng hệ thống.
- **Nhiệt độ CPU** hiển thị số đo bằng °C khi Linux cung cấp cảm biến CPU tương thích.

Widget nhận dữ liệu trực tiếp từ ứng dụng wallpaper khoảng hai giây một lần. Bố cục đã lưu với các widget riêng lẻ trước đây tự chuyển sang widget gộp.

## 6. Viết widget tùy chỉnh

Các widget đi kèm nằm trong `wallpapers/widgets/built-in/`. Mỗi widget đăng ký một ID và tự tạo nội dung của nó. Wallpaper tự tạo thẻ, ô bật tắt và tay nắm kéo thả.

Thêm mã vào `~/.config/omarchy/wallpapers/widgets/custom.js`. Trình cài đặt chỉ tạo tệp này khi tệp chưa tồn tại.

```js
WallpaperWidgets.register({
  id: 'hello',
  label: 'Lời chào',
  mount(content) {
    content.textContent = 'Xin chào!';
  }
});
```

Khởi động lại dịch vụ bằng `systemctl --user restart omarchy-html-wallpaper`, rồi mở **Chỉnh sửa → Widget** để bật widget mới. Giữ nguyên ID khi đổi tên hoặc cập nhật mã để wallpaper khôi phục lựa chọn và vị trí đã lưu. Dùng ID gồm chữ thường ASCII, chữ số và dấu gạch ngang, bắt đầu bằng một chữ cái.

`mount(content, { readStorage, writeStorage })` chạy một lần khi tải wallpaper. Widget có thể giữ trạng thái khi bạn ẩn hoặc chuyển giao diện. Nếu widget cần lưu dữ liệu, hãy dùng khóa riêng có chứa ID của nó. Chỉ thêm mã JavaScript bạn tin cậy vào tệp này.
