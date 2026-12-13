# GD Painter

Mod Geode: vẽ icon cho nhiều gamemode cùng lúc, rồi xuất ra bộ PNG.

## Cài đặt
1. Cài Geode CLI và SDK theo docs.geode-sdk.org, rồi đặt biến môi trường `GEODE_SDK`.
2. Chạy `geode new` để lấy template. Dùng `mod.json` và `CMakeLists.txt` trong template (đúng phiên bản Geode bạn cài) và giữ thư mục `src/` của mod này.
3. Chạy `geode build`, rồi cài file `.geode` theo hướng dẫn của Geode.
4. Vào Garage, chọn tab icon, bấm nút **Paint** ở góc dưới phải.

## Cách dùng
- Tick `[x]` các mode muốn vẽ. Mọi nét vẽ được áp dụng cho tất cả mode đã tick cùng lúc.
- `View` đổi mode đang hiển thị trên canvas. `All` tick hoặc bỏ tick toàn bộ.
- Brush: Pixel (khối vuông cứng), Round (tròn cứng), Soft (mềm, viền mờ), Erase (tẩy).
- `-` / `+` chỉnh kích thước nét, 16 màu trong bảng.
- Undo / Redo giữ tối đa 40 bước.
- Export ghi PNG cho các mode có nét vẽ, kèm `pack.json`, vào thư mục save của mod. Đường dẫn được ghi trong log Geode.

## Trạng thái kiểm tra
- **Đã test:** phần lõi (`src/core`): brush, alpha blend, nhiều mode cùng lúc, undo/redo, ghi PNG. Chạy `tests/test_core.cpp` bằng `g++ -std=c++17 -Wall -Wextra tests/test_core.cpp -o test_core && ./test_core`. File PNG xuất ra đã được đọc lại và kiểm tra CRC, zlib, pixel.
- **Chưa test:** phần UI trong game (`PainterPopup.cpp`, `main.cpp`). Chưa biên dịch với Geode SDK và chưa chạy trong game. Tên API (Popup, ButtonSprite, CCTexture2D, touch dispatcher) viết theo Geode và cocos2d phổ biến, có thể cần chỉnh theo phiên bản SDK.

## Cần làm tiếp
1. `FRAME_NAMES` trong `src/core/Config.hpp` là phỏng đoán. Dump `CCSpriteFrameCache` trong game để lấy tên frame thật.
2. `EXPORT_SIZE` nên bằng kích thước frame thật của GD.
3. Pack hiện là thư mục PNG kèm `pack.json`. Để nạp vào một texture loader cụ thể, cần đổi tên và cấu trúc file theo README của loader đó.
4. Vị trí nút Paint trong `main.cpp` có thể đè nút khác, cần chỉnh theo giao diện thật.
5. Font của GD không có chữ tiếng Việt có dấu, nên UI dùng tiếng Anh không dấu.
