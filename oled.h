#ifndef OLED_H
#define OLED_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "NtpTime.h"

// 1.3" SH1106 128x64 OLED over I2C.
class OledDisplay {
public:
  OledDisplay();
  bool begin();

  // Draws one full frame and pushes it to the panel.
  // time may be nullptr before the first NTP sync.
  void render(float levelCm, float percent, float distanceCm, const char *status,
              bool wifiConnected, int rssi, const DateTime *time);

private:
  void drawLevelBar(float percent);

  Adafruit_SH1106G display;
  bool found = false;
};

#endif
