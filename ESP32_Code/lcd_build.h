#include "FontMaker.h"
#include <Adafruit_SSD1306.h>
#include <Adafruit_SH1106.h>

// Cấu hình màn hình OLED và font chữ
#define SCREEN_WIDTH 128  // Điền chiều rộng thực tế của màn hình trong pixels
#define SCREEN_HEIGHT 64  // Điền chiều cao thực tế của màn hình trong pixels
#define NUM_SQUARES 6
#define OLED_SDA 21
#define OLED_SCL 22
// set font
#define FONT SPKT1

Adafruit_SH1106 lcd(OLED_SDA, OLED_SCL);
// Hàm đặt một pixel trên màn hình
void setpx(int16_t x, int16_t y, uint16_t color) {
  lcd.drawPixel(x, y, color);
}

// Tạo đối tượng font với hàm vẽ pixel
MakeFont font(&setpx);

// Hàm in văn bản lên màn hình tại vị trí x, y
void printLCD(int x, int y, String body) {
  font.print(x, y, body, WHITE, BLACK);
}

// Hàm cập nhật màn hình với nội dung từ hàm runtime
void displayLCD(std::function<void()> runtime) {
  lcd.clearDisplay();
  font.set_font(FONT);
  runtime();  // Gọi hàm runtime
  lcd.display();  // Hiển thị nội dung mới lên màn hình
}

// Hàm xóa màn hình
void clearDisplay() {
  lcd.clearDisplay();
}
void initLCD() {
  lcd.begin(SH1106_SWITCHCAPVCC, 0x3C);
}
