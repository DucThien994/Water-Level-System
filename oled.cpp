#include "oled.h"

// Keep the bus at 400 kHz (I2C Fast-mode) both during and after transfers.
// The library default drops the bus back to 100 kHz after each transfer.
static const uint32_t I2C_FAST_MODE_HZ = 400000;
static const uint8_t OLED_I2C_ADDR = 0x3C;

// Level bar geometry (pixels)
static const int BAR_X = 14, BAR_Y = 0, BAR_W = 100, BAR_H = 20;
static const int PCT_TEXT_X = 28, PCT_CHAR_W = 12;  // text size 2 = 12 px per character

OledDisplay::OledDisplay()
    : display(128, 64, &Wire, -1, I2C_FAST_MODE_HZ, I2C_FAST_MODE_HZ) {}

bool OledDisplay::begin() {
  Serial.println("Initializing OLED SH1106...");

  for (int attempt = 0; attempt < 5 && !found; attempt++) {
    found = display.begin(OLED_I2C_ADDR, true);
  }
  if (!found) {
    Serial.println("ERROR: OLED SH1106 not found at 0x3C");
    return false;
  }
  Serial.println("OLED SH1106 initialized");

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE, SH110X_BLACK);
  display.setCursor(0, 20);
  display.println("WATER LEVEL SYSTEM");
  display.setCursor(20, 40);
  display.println("STARTING...");
  display.display();
  delay(2000);
  return true;
}

void OledDisplay::drawLevelBar(float percent) {
  const int fillW = (int)(constrain(percent, 0.0f, 100.0f) * (BAR_W - 4) / 100.0f);
  display.drawRect(BAR_X, BAR_Y, BAR_W, BAR_H, SH110X_WHITE);
  display.fillRect(BAR_X + 2, BAR_Y + 2, fillW, BAR_H - 4, SH110X_WHITE);

  // Percentage drawn over the bar: each character is inverted (black on white)
  // when more than half of it sits on the filled part, so it stays readable.
  char buf[12];
  snprintf(buf, sizeof(buf), "%.1f%%", percent);
  display.setTextSize(2);
  const size_t len = strlen(buf);
  for (size_t i = 0; i < len; i++) {
    const int charLeft = PCT_TEXT_X + (int)i * PCT_CHAR_W;
    const int overlapStart = max(charLeft, BAR_X + 2);
    const int overlapEnd = min(charLeft + PCT_CHAR_W, BAR_X + 2 + fillW);
    const int overlap = max(0, overlapEnd - overlapStart);

    if (overlap * 2 > PCT_CHAR_W) {
      display.setTextColor(SH110X_BLACK, SH110X_WHITE);
    } else {
      display.setTextColor(SH110X_WHITE, SH110X_BLACK);
    }
    display.setCursor(charLeft, 3);
    display.write(buf[i]);
  }
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE, SH110X_BLACK);
}

void OledDisplay::render(float levelCm, float percent, float distanceCm, const char *status,
                         bool wifiConnected, int rssi, const DateTime *time) {
  if (!found) return;

  display.clearDisplay();
  drawLevelBar(percent);

  char buf[24];
  snprintf(buf, sizeof(buf), "Level: %3.1f cm", levelCm);
  display.setCursor(0, 21);
  display.println(buf);

  snprintf(buf, sizeof(buf), "Dist:  %3.1f cm", distanceCm);
  display.setCursor(0, 31);
  display.println(buf);

  display.setCursor(0, 41);
  display.print("Status: ");
  display.println(status);

  display.setCursor(85, 41);
  if (wifiConnected) {
    snprintf(buf, sizeof(buf), "(%d)", rssi);
    display.print(buf);
  } else {
    display.print("X");
  }

  if (time != nullptr) {
    snprintf(buf, sizeof(buf), "%02u:%02u %02u/%02u",
             time->hour, time->minute, time->day, time->month);
  } else {
    snprintf(buf, sizeof(buf), "--:-- --/--");
  }
  display.setCursor(30, 54);
  display.println(buf);

  display.display();
}
