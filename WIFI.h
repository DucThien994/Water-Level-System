#ifndef WIFI_H
#define WIFI_H

#include <Arduino.h>
#include <WiFi.h>
#include "secrets.h"  // WIFI_SSID / WIFI_PASSWORD, not committed (see secrets_example.h)

class WifiConnection {
public:
  // Starts the station and waits up to timeoutMs for the first connection.
  bool begin(uint32_t timeoutMs);

  // Non-blocking: asks the driver to reconnect, at most once per retryPeriodMs.
  void maintain(uint32_t retryPeriodMs);

  bool isConnected() const;
  int rssi() const;  // dBm; 0 when disconnected
  String macAddress() const;

private:
  uint32_t lastRetryMs = 0;
};

#endif
