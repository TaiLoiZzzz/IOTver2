#ifndef DRAWER_BUILD_H
#define DRAWER_BUILD_H

// Lưu ý: File này cần truy cập vào đối tượng 'lcd', 
// nên nó phải được include SAU khi 'lcd' đã được định nghĩa.

// ===== VẼ TICK (Dấu tích xanh/thành công) =====
void drawTick(int x, int y) {
  lcd.drawLine(x, y, x + 4, y + 4, WHITE);
  lcd.drawLine(x + 4, y + 4, x + 10, y - 4, WHITE);
}

// ===== VẼ 1 Ô TRẠNG THÁI =====
void drawBox(int x, int y, const char* label, int stateType) {
  // stateType: 0 = OFF (X), 1 = ON (✔), 2 = WARNING (!)
  lcd.drawRect(x, y, 64, 32, WHITE);

  // Label góc trên bên trái
  lcd.setTextSize(1);
  lcd.setTextColor(WHITE);
  lcd.setCursor(x + 4, y + 4);
  lcd.print(label);

  // Tọa độ trung tâm để vẽ icon
  int cx = x + 32;
  int cy = y + 20;

  if (stateType == 1) {
    drawTick(cx - 5, cy - 2);
  } else if (stateType == 2) {
    lcd.setCursor(cx - 3, cy - 7);
    lcd.print("!");
  } else {
    lcd.setCursor(cx - 3, cy - 7);
    lcd.print("X");
  }
}

// ===== HÀM VẼ TỔNG THỂ (DASHBOARD) =====
void drawDashboard(bool led1, bool led2, bool wifi, bool door) {
  lcd.clearDisplay();

  // Ô 1: LED1 (Góc trên trái)
  drawBox(0, 0, "LED1", led1 ? 1 : 0);

  // Ô 2: LED2 (Góc trên phải)
  drawBox(64, 0, "LED2", led2 ? 1 : 0);

  // Ô 3: WIFI (Góc dưới trái)
  // Nếu mất wifi (false) thì hiện dấu chấm than cảnh báo (2)
  drawBox(0, 32, "WIFI", wifi ? 1 : 2);

  // Ô 4: DOOR (Góc dưới phải)
  drawBox(64, 32, "DOOR", door ? 1 : 0);

  lcd.display();
}

#endif
