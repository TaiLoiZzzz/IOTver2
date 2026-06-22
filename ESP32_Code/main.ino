#include <WiFiClient.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <ESP.h>
#include <ESP32Servo.h>
#include <Adafruit_Fingerprint.h>
#include <Preferences.h>

#include "lcd_build.h"
#include "wifi_build.h"
#include "drawer_build.h"

// ================= CONFIG =================
#define LED_P1 25
#define LED_P2 33
#define SERVO_PIN 26

// Cấu hình kết nối tới Node.js Web Server vừa tạo
const char* serverUrl = "http://quachtailoi.id.vn/api/esp32/sync";
// Mẹo: Khi code chạy thử trên local mạng LAN, có thể dùng:
// const char* serverUrl = "http://192.168.1.xxx:3000/api/esp32/sync";

Servo doorServo;
Preferences pref;
bool v5State = false;

// Biến trạng thái
bool state_bed1 = false;
bool state_bed2 = false;
bool state_door = false; 

// ================= FINGERPRINT =================
HardwareSerial mySerial(2);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);
bool enrollRunning = false;
uint8_t enrollStep = 0;
uint8_t enrollID = 0;
bool deleteRunning = false;
int p = -1;
unsigned long tEnroll = 0;

// ================= HÀM LƯU/ĐỌC TRẠNG THÁI =================
void saveStates() {
  pref.begin("door-app", false);
  pref.putBool("l1", state_bed1);
  pref.putBool("l2", state_bed2);
  pref.putBool("dr", state_door);
  pref.end();
  Serial.println("💾 [Log] Đã lưu trạng thái vào bộ nhớ!");
}

void loadStates() {
  pref.begin("door-app", true);
  state_bed1 = pref.getBool("l1", false);
  state_bed2 = pref.getBool("l2", false);
  state_door = pref.getBool("dr", false);
  pref.end();

  digitalWrite(LED_P1, state_bed1);
  digitalWrite(LED_P2, state_bed2);
  doorServo.write(state_door ? 90 : 0);
  Serial.println("📖 [Log] Đã tải lại trạng thái cũ từ Flash!");
}

// ================= HÀM ĐIỀU KHIỂN CỬA =================
void toggleDoor() {
  state_door = !state_door; 

  if (state_door) {
    Serial.println("🚪 [Hệ thống] Lệnh: MỞ CỬA");
    doorServo.write(90);
    lcd.clearDisplay();
    font.set_font(SPKT1);
    font.print(0, 0, "Cửa Mở !", WHITE, BLACK);
    lcd.display();
  } else {
    Serial.println("🔒 [Hệ thống] Lệnh: ĐÓNG CỬA");
    doorServo.write(0);
    lcd.clearDisplay();
    font.set_font(SPKT1);
    font.print(0, 0, "Cửa Đóng !", WHITE, BLACK);
    lcd.display();
  }

  saveStates();
}

// ================= CÁC HÀM CẢM BIẾN =================
uint8_t findEmptyID() {
  for (uint8_t i = 1; i < 128; i++) {
    if (finger.loadModel(i) != FINGERPRINT_OK) return i;
  }
  return 0;
}

void resetEnroll() {
  enrollRunning = false;
  enrollStep = 0;
}

void resetDelete() {
  deleteRunning = false;
}

void handleEnroll() {
  if (!enrollRunning) return;
  switch (enrollStep) {
    case 0:
      Serial.println("👉 [Finger] Đặt tay lần 1");
      lcd.clearDisplay();
      lcd.drawBitmap( 32, 0, FinPr_start_bits, FinPr_start_width, FinPr_start_height, WHITE);
      font.set_font(SPKT1);
      font.print(0, 0, "Đang", WHITE, BLACK);
      font.print(0, 25, "Quét", WHITE, BLACK);
      lcd.display();
      enrollStep = 1;
      break;
    case 1:
      p = finger.getImage();
      if (p == FINGERPRINT_OK) {
        Serial.println("📸 [Finger] Ảnh 1 OK");
        if (finger.image2Tz(1) == FINGERPRINT_OK) {
          enrollStep = 2;
          tEnroll = millis();
        } else {
          resetEnroll();
        }
      }
      break;
    case 2:
      if (millis() - tEnroll > 100) {
        Serial.println("👉 [Finger] Nhấc tay");
        enrollStep = 3;
      }
      break;
    case 3:
      if (finger.getImage() == FINGERPRINT_NOFINGER) {
        Serial.println("👉 [Finger] Đặt lại tay");
        lcd.clearDisplay();
        font.set_font(SPKT1);
        font.print(0, 0, "Nhấc Tay Lên", WHITE, BLACK);
        font.print(0, 20, "Để Xác Nhận", WHITE, BLACK);
        font.print(0, 40, "Lại Vân Tay", WHITE, BLACK);
        lcd.display();
        delay(1000);
        lcd.clearDisplay();
        lcd.drawBitmap( 32, 0, FinPr_start_bits, FinPr_start_width, FinPr_start_height, WHITE);
        font.set_font(SPKT1);
        font.print(0, 0, "Đang", WHITE, BLACK);
        font.print(0, 25, "Quét", WHITE, BLACK);
        lcd.display();
        enrollStep = 4;
      }
      break;
    case 4:
      p = finger.getImage();
      if (p == FINGERPRINT_OK) {
        if (finger.image2Tz(2) == FINGERPRINT_OK) {
          enrollStep = 5;
        } else {
          lcd.clearDisplay();
          font.set_font(SPKT1);
          font.print(0, 0, "Lỗi Quét", WHITE, BLACK);
          font.print(0, 25, "Thử Lại!", WHITE, BLACK);
          lcd.display();
          delay(1500);
          resetEnroll();
        }
      }
      break;
    case 5:
      if (finger.createModel() == FINGERPRINT_OK) {
        lcd.clearDisplay();
        lcd.drawBitmap( 34, 0, FinPr_valid_bits, FinPr_valid_width, FinPr_valid_height, WHITE);
        lcd.display();
        delay(1000);
        enrollStep = 6;
      } else {
        Serial.println("❌ [Finger] Vân tay không khớp!");
        lcd.clearDisplay();
        font.set_font(SPKT1);
        font.print(0, 0, "Không Khớp", WHITE, BLACK);
        font.print(0, 25, "Thất Bại!", WHITE, BLACK);
        lcd.display();
        delay(2000);
        resetEnroll();
      }
      break;
    case 6:
      if (finger.storeModel(enrollID) == FINGERPRINT_OK) {
        lcd.clearDisplay();
        font.set_font(SPKT1);
        font.print(0, 0, "Thêm Vân Tay", WHITE, BLACK);
        font.print(0, 25, "Thành Công", WHITE, BLACK);
        lcd.display();
        delay(1000);
      }
      resetEnroll();
      break;
  }
}

void handleDelete() {
  if (!deleteRunning) return;
  int p = finger.getImage();
  if (p != FINGERPRINT_OK) return;

  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) {
    resetDelete();
    return;
  }

  p = finger.fingerSearch();
  if (p == FINGERPRINT_OK) {
    if (finger.deleteModel(finger.fingerID) == FINGERPRINT_OK) {
      lcd.clearDisplay();
      font.set_font(SPKT1);
      font.print(0, 0, "Xóa Vân Tay", WHITE, BLACK);
      font.print(0, 25, "Thành Công!", WHITE, BLACK);
      lcd.display();
      delay(1500);
    }
  } else {
    Serial.println("❌ [Finger] Vân tay không tồn tại để xóa!");
    lcd.clearDisplay();
    font.set_font(SPKT1);
    font.print(0, 0, "Vân Tay", WHITE, BLACK);
    font.print(0, 25, "Không Hợp Lệ!", WHITE, BLACK);
    lcd.display();
    delay(1500);
  }
  resetDelete(); 
}

void checkFingerprintAlways() {
  int p = finger.getImage();
  if (p != FINGERPRINT_OK) return;
  
  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) return;

  p = finger.fingerSearch();
  if (p == FINGERPRINT_OK) {
    toggleDoor(); 
    delay(1000); 
  } else {
    Serial.println("❌ [Finger] Vân tay chưa được đăng ký!");
    lcd.clearDisplay();
    font.set_font(SPKT1);
    font.print(0, 0, "Vân Tay", WHITE, BLACK);
    font.print(0, 25, "Chưa Đăng Ký !", WHITE, BLACK);
    lcd.display();
    delay(1500); 
  }
}

// ================= ĐỒNG BỘ VỚI WEB SERVER =================
unsigned long lastSyncTime = 0;
const unsigned long syncInterval = 1000;

void syncWithServer() {
  if (WiFi.status() != WL_CONNECTED) {
    connectToWiFi();
    return;
  }

  HTTPClient http;
  http.begin(serverUrl);
  http.addHeader("Content-Type", "application/json");

  // Gửi trạng thái lên server
  StaticJsonDocument<256> docSend;
  docSend["V0"] = state_bed1 ? 1 : 0;
  docSend["V1"] = state_bed2 ? 1 : 0;
  docSend["V4"] = state_door ? 1 : 0;
  docSend["V2"] = enrollRunning ? 1 : 0;
  docSend["V3"] = deleteRunning ? 1 : 0;
  
  String requestBody;
  serializeJson(docSend, requestBody);

  int httpResponseCode = http.POST(requestBody);

  if (httpResponseCode > 0) {
    String response = http.getString();
    
    // Parse JSON server trả về để kích hoạt thiết bị
    StaticJsonDocument<512> docRecv;
    DeserializationError error = deserializeJson(docRecv, response);
    
    if (!error) {
      if (docRecv.containsKey("V0")) {
        bool v0 = docRecv["V0"].as<int>() == 1;
        if (v0 != state_bed1) {
          state_bed1 = v0;
          digitalWrite(LED_P1, state_bed1);
          saveStates();
        }
      }
      if (docRecv.containsKey("V1")) {
        bool v1 = docRecv["V1"].as<int>() == 1;
        if (v1 != state_bed2) {
          state_bed2 = v1;
          digitalWrite(LED_P2, state_bed2);
          saveStates();
        }
      }
      if (docRecv.containsKey("V4")) {
        bool v4 = docRecv["V4"].as<int>() == 1;
        if (v4 != state_door) {
          state_door = v4;
          doorServo.write(state_door ? 90 : 0);
          lcd.clearDisplay();
          font.set_font(SPKT1);
          font.print(0, 0, state_door ? "Cửa Mở !" : "Cửa Đóng !", WHITE, BLACK);
          lcd.display();
          saveStates();
        }
      }
      if (docRecv.containsKey("V2")) {
        bool v2 = docRecv["V2"].as<int>() == 1;
        if (v2 && !enrollRunning) {
          finger.getTemplateCount();
          enrollID = findEmptyID();
          if (enrollID != 0) { enrollRunning = true; enrollStep = 0; }
        }
      }
      if (docRecv.containsKey("V3")) {
        bool v3 = docRecv["V3"].as<int>() == 1;
        if (v3 && !deleteRunning) {
          lcd.clearDisplay();
          lcd.drawBitmap( 32, 0, FinPr_start_bits, FinPr_start_width, FinPr_start_height, WHITE);
          font.set_font(SPKT1);
          font.print(0, 0, "Đang", WHITE, BLACK);
          font.print(0, 25, "Quét", WHITE, BLACK);
          lcd.display();
          deleteRunning = true;
        }
      }
    }
  }
  http.end();
}

// ================= SETUP & LOOP =================
void setup() {
  Serial.begin(115200);
  initLCD();
  pinMode(LED_P1, OUTPUT);
  pinMode(LED_P2, OUTPUT);
  loadStates();
  doorServo.attach(SERVO_PIN);
  connectToWiFi();
  
  mySerial.begin(57600, SERIAL_8N1, 16, 17);
  finger.begin(57600);
}

void loop() {
  // Sync với Server định kỳ
  if (millis() - lastSyncTime > syncInterval) {
    lastSyncTime = millis();
    syncWithServer();
  }

  // Quản lý phần cứng & Dashboard
  if (enrollRunning) {
    handleEnroll();
  } 
  else if (deleteRunning) {
    handleDelete();
  } 
  else {
    checkFingerprintAlways();
    drawDashboard(state_bed1, state_bed2, (WiFi.status() == WL_CONNECTED), state_door);
  }
}
