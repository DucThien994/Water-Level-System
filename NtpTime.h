#ifndef NTP_TIME_H
#define NTP_TIME_H

#include <Arduino.h>
#include <NTPClient.h>
#include <WiFiUdp.h>

struct DateTime {
  uint16_t year;
  uint8_t month;    // 1-12
  uint8_t day;      // 1-31
  uint8_t weekday;  // 0 = Sunday
  uint8_t hour;
  uint8_t minute;
  uint8_t second;
};

// Local time from NTP (UTC+7). There is no hardware RTC on this board.
class NtpTime {
public:
  NtpTime();
  void begin();

  // Re-syncs with the NTP server once per update interval (60 s).
  // May block for up to ~1 s while waiting for the server, which is why it
  // runs in the network task on Core 0 and never in the sensor loop.
  void update();

  // Returns false until the first successful sync.
  bool read(DateTime &out);

private:
  WiFiUDP udp;
  NTPClient client;
};

#endif
