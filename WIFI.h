#ifndef WIFI_H
#define WIFI_H

#include <Arduino.h>
#include <WiFi.h>
#include "secrets.h"  // WIFI_SSID / WIFI_PASSWORD, not committed (see secrets_example.h)

class WIFI_MANAGER {
private:
  const char* TenWiFi = WIFI_SSID;
  const char* MatKhauWiFi = WIFI_PASSWORD;

public:
  void KetNoiWiFi(int ThoiGianChoKetNoi);
  String LaySoMAC(void);
  int TinhDoManhCuaWiFi(void);
};

#endif