cat << 'EOF' > README.md
# SmartSecurityEdge: Hệ Thống Giám Sát An Ninh Cạnh Tích Hợp AIoT

**SmartSecurityEdge** là một dự án hệ thống nhúng thông minh được thiết kế để giám sát an ninh và an toàn hàng hóa dựa trên các cảm biến thời gian thực. Hệ thống sử dụng SoC ESP32 để xử lý dữ liệu cạnh (Edge Processing), phát hiện các biến cố bất thường như va chạm hoặc nghiêng đổ, đồng thời tự động kích hoạt chụp ảnh từ xa qua giao diện Web để lưu trữ bằng chứng.

## 🚀 Tính Năng Chính
*   **Giám sát khoảng cách:** Sử dụng cảm biến siêu âm (Ultrasonic) để phát hiện vật cản hoặc sự xâm nhập trong phạm vi gần (< 10cm).
*   **Phát hiện biến động vật lý:** Tích hợp IMU MPU6050 để nhận diện độ nghiêng (Tilt) và gia tốc đột ngột, giúp cảnh báo khi hàng hóa bị rơi hoặc dịch chuyển trái phép.
*   **Tự động chụp ảnh từ xa:** Hệ thống tự động gửi yêu cầu HTTP để kích hoạt ESP32-CAM chụp ảnh khi phát hiện sự cố.
*   **Kết nối Cloud:** Đẩy dữ liệu cảm biến lên **ThingSpeak** qua giao thức HTTP/MQTT để giám sát từ xa.
*   **Xử lý đa nhiệm:** Sử dụng **FreeRTOS** để quản lý các Task đọc cảm biến và truyền thông độc lập, đảm bảo tính ổn định và thời gian thực.

## 🛠 Công Nghệ & Linh Kiện
*   **Vi điều khiển:** ESP32 (Chạy ESP-IDF Framework).
*   **Cảm biến:** MPU6050 (I2C), HC-SR04 (Ultrasonic).
*   **Camera:** ESP32-CAM (Web Server mode).
*   **Ngôn ngữ:** C (ESP-IDF), Python (Dành cho script xử lý hình ảnh tập trung).
*   **Giao thức:** I2C, HTTP, MQTT.

## 📐 Sơ Đồ Kết Nối (Pinout)
| Linh kiện | Chân ESP32 | Chức năng |
| :--- | :--- | :--- |
| **MPU6050 SDA** | GPIO 21 | Truyền dữ liệu I2C |
| **MPU6050 SCL** | GPIO 22 | Xung nhịp I2C |
| **HC-SR04 Trigger**| GPIO 5 | Kích hoạt sóng siêu âm |
| **HC-SR04 Echo** | GPIO 18 | Nhận phản hồi siêu âm |
| **LED Indicator** | GPIO 2 | Đèn báo trạng thái lỗi |

## 🏗 Cấu Trúc Thư Mục
```text
SmartSecurityEdge/
├── main/
│   ├── main.c           # Logic chính: Khởi tạo Wi-Fi, FreeRTOS Tasks
│   └── CMakeLists.txt   # Cấu hình build cho ESP-IDF
├── build/               # Thư mục chứa file sau biên dịch (đã bỏ qua trong .gitignore)
├── sdkconfig            # File cấu hình hệ thống ESP32
└── README.md            # Tài liệu hướng dẫn dự án
