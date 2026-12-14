#include "WIFI.h"

bool WifiConnection::begin(uint32_t timeoutMs) {
  Serial.println("\nConnecting WiFi...");
  Serial.print("SSID: ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  const uint32_t start = millis();
  while (!isConnected() && (uint32_t)(millis() - start) < timeoutMs) {
    Serial.print(".");
    delay(500);
  }

  if (isConnected()) {
    Serial.println("\nWiFi connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("MAC: ");
    Serial.println(macAddress());
    return true;
  }
  Serial.println("\nCannot connect WiFi, will keep retrying in the background");
  return false;
}

void WifiConnection::maintain(uint32_t retryPeriodMs) {
  if (isConnected()) return;
  const uint32_t now = millis();
  if ((uint32_t)(now - lastRetryMs) < retryPeriodMs) return;
  lastRetryMs = now;
  Serial.println("WiFi lost, reconnecting...");
  WiFi.reconnect();  // returns immediately; the driver connects in the background
}

bool WifiConnection::isConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

int WifiConnection::rssi() const {
  return isConnected() ? WiFi.RSSI() : 0;
}

String WifiConnection::macAddress() const {
  return WiFi.macAddress();
}
