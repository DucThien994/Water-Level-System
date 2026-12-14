#include "NtpTime.h"
#include <time.h>

static const long UTC_OFFSET_S = 7 * 3600;         // Vietnam, UTC+7
static const unsigned long UPDATE_INTERVAL_MS = 60000;
static const unsigned long MIN_VALID_EPOCH = 1700000000UL;  // anything earlier means "not synced yet"

NtpTime::NtpTime() : client(udp, "asia.pool.ntp.org", UTC_OFFSET_S, UPDATE_INTERVAL_MS) {}

void NtpTime::begin() {
  client.begin();
  Serial.println("NTP client initialized");
}

void NtpTime::update() {
  client.update();
}

bool NtpTime::read(DateTime &out) {
  const unsigned long epoch = client.getEpochTime();  // already shifted to local time
  if (epoch < MIN_VALID_EPOCH) return false;

  time_t t = (time_t)epoch;
  struct tm tmv;
  gmtime_r(&t, &tmv);  // reentrant version: safe to call from a FreeRTOS task

  out.year = tmv.tm_year + 1900;
  out.month = tmv.tm_mon + 1;
  out.day = tmv.tm_mday;
  out.weekday = tmv.tm_wday;
  out.hour = tmv.tm_hour;
  out.minute = tmv.tm_min;
  out.second = tmv.tm_sec;
  return true;
}
