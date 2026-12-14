#include <Arduino.h>
#include <Wire.h>
#include <WebServer.h>

#include "main.h"
#include "WIFI.h"
#include "Ultrasonic.h"
#include "oled.h"
#include "NtpTime.h"
#include "Website.h"

// ======================= Task layout =======================
// Core 0 - netTask:     Wi-Fi health, reconnect, RSSI, NTP sync (may block ~1 s)
// Core 1 - Arduino loop: ultrasonic sampling, alarm logic, OLED, HTTP requests
// The only data crossing cores is NetStatus, guarded by netMutex.
static const BaseType_t NET_CORE = 0;
static const uint32_t NET_TASK_STACK = 8192;
static const UBaseType_t NET_TASK_PRIORITY = 1;

enum class LevelStatus { NORMAL, HIGH_LEVEL, LOW_LEVEL, SENSOR_FAULT };

struct NetStatus {
  bool connected;
  int rssi;
  bool timeValid;
  DateTime time;
};

// ---------------- Objects ----------------
static WifiConnection wifi;
static NtpTime ntp;
static Ultrasonic sensor(TRIG_PIN, ECHO_PIN);
static MedianFilter5 levelFilter;
static OledDisplay oled;
static WebServer server(80);

// ---------------- Shared between cores (guarded by netMutex) ----------------
static SemaphoreHandle_t netMutex = nullptr;
static NetStatus netShared = {};

// ---------------- Core 1 state (loop + HTTP handlers only) ----------------
static LevelStatus status = LevelStatus::NORMAL;
static float levelCm = 0.0f;
static float percent = 0.0f;
static bool alarmOn = false;
static uint8_t failedReadings = 0;
static uint32_t lastSampleMs = 0;

static const char *statusText(LevelStatus s) {
  switch (s) {
    case LevelStatus::HIGH_LEVEL:   return "HIGH";
    case LevelStatus::LOW_LEVEL:    return "LOW";
    case LevelStatus::SENSOR_FAULT: return "FAULT";
    default:                        return "NORMAL";
  }
}

static Telemetry currentTelemetry() {
  return Telemetry{percent, alarmOn, statusText(status)};
}

// Threshold check with hysteresis: an alarm clears only after the level has
// moved ALARM_HYSTERESIS_CM back inside the normal band.
static LevelStatus evaluateLevel(float level, LevelStatus previous) {
  if (level >= HIGH_WATER_LEVEL_CM) return LevelStatus::HIGH_LEVEL;
  if (level <= LOW_WATER_LEVEL_CM) return LevelStatus::LOW_LEVEL;
  if (previous == LevelStatus::HIGH_LEVEL && level > HIGH_WATER_LEVEL_CM - ALARM_HYSTERESIS_CM)
    return LevelStatus::HIGH_LEVEL;
  if (previous == LevelStatus::LOW_LEVEL && level < LOW_WATER_LEVEL_CM + ALARM_HYSTERESIS_CM)
    return LevelStatus::LOW_LEVEL;
  return LevelStatus::NORMAL;
}

static void applyOutputs(LevelStatus s) {
  switch (s) {
    case LevelStatus::HIGH_LEVEL:
    case LevelStatus::LOW_LEVEL:
      alarmOn = true;
      digitalWrite(ALERT_LED_PIN, HIGH);
      digitalWrite(OUTPUT_PIN, HIGH);
      break;
    case LevelStatus::SENSOR_FAULT:
      // Blink the LED to show a sensor problem; keep the output off so a lost
      // echo is never mistaken for an empty tank (false dry-run alarm).
      alarmOn = !alarmOn;
      digitalWrite(ALERT_LED_PIN, alarmOn ? HIGH : LOW);
      digitalWrite(OUTPUT_PIN, LOW);
      break;
    default:
      alarmOn = false;
      digitalWrite(ALERT_LED_PIN, LOW);
      digitalWrite(OUTPUT_PIN, LOW);
      break;
  }
}

// ======================= Core 0: network task =======================
static void netTask(void *) {
  TickType_t lastWake = xTaskGetTickCount();
  for (;;) {
    wifi.maintain(WIFI_RETRY_PERIOD_MS);

    NetStatus local = {};
    local.connected = wifi.isConnected();
    local.rssi = wifi.rssi();
    if (local.connected) ntp.update();
    local.timeValid = ntp.read(local.time);

    if (xSemaphoreTake(netMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
      netShared = local;
      xSemaphoreGive(netMutex);
    }
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(NET_TASK_PERIOD_MS));
  }
}

static NetStatus readNetStatus() {
  NetStatus copy = {};
  if (xSemaphoreTake(netMutex, pdMS_TO_TICKS(5)) == pdTRUE) {
    copy = netShared;
    xSemaphoreGive(netMutex);
  }
  return copy;
}

// ======================= Setup =======================
void system_init() {
  Serial.begin(115200);
  Serial.println(F("\n=== SMART WATER LEVEL MONITOR ==="));

  pinMode(ALERT_LED_PIN, OUTPUT);
  pinMode(OUTPUT_PIN, OUTPUT);
  pinMode(EMITTER_PIN, OUTPUT);
  digitalWrite(ALERT_LED_PIN, LOW);
  digitalWrite(OUTPUT_PIN, LOW);
  digitalWrite(EMITTER_PIN, LOW);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);  // I2C Fast-mode

  Serial.println("1. Connecting WiFi...");
  wifi.begin(WIFI_BOOT_TIMEOUT_MS);

  Serial.println("2. Initializing OLED and sensor...");
  oled.begin();
  sensor.begin();

  Serial.println("3. Initializing NTP...");
  ntp.begin();

  netMutex = xSemaphoreCreateMutex();
  configASSERT(netMutex != nullptr);
  xTaskCreatePinnedToCore(netTask, "netTask", NET_TASK_STACK, nullptr,
                          NET_TASK_PRIORITY, nullptr, NET_CORE);

  web_begin(server, currentTelemetry);
  Serial.println(F("=== SYSTEM READY ==="));
}

// ======================= Core 1: main loop =======================
void system_loop() {
  server.handleClient();

  const uint32_t now = millis();
  if ((uint32_t)(now - lastSampleMs) < SAMPLE_PERIOD_MS) return;
  lastSampleMs = now;

  float distanceCm;
  if (sensor.readDistanceCm(distanceCm)) {
    failedReadings = 0;
    float level = SENSOR_HEIGHT_CM - levelFilter.update(distanceCm);
    levelCm = constrain(level, 0.0f, TANK_MAX_DEPTH_CM);
    percent = levelCm / TANK_MAX_DEPTH_CM * 100.0f;
    status = evaluateLevel(levelCm, status == LevelStatus::SENSOR_FAULT ? LevelStatus::NORMAL : status);
  } else if (failedReadings < SENSOR_FAULT_COUNT) {
    failedReadings++;  // tolerate a few lost echoes, keep the last good level
    if (failedReadings == SENSOR_FAULT_COUNT) {
      status = LevelStatus::SENSOR_FAULT;
      levelFilter.reset();  // start fresh once the sensor recovers
    }
  }
  applyOutputs(status);

  const NetStatus net = readNetStatus();
  const float shownDistance = SENSOR_HEIGHT_CM - levelCm;

  Serial.printf("LEVEL: %.1f cm | %.1f%% | STATUS: %s | WiFi: %s (%d dBm)\n",
                levelCm, percent, statusText(status),
                net.connected ? "OK" : "DOWN", net.rssi);

  oled.render(levelCm, percent, shownDistance, statusText(status),
              net.connected, net.rssi, net.timeValid ? &net.time : nullptr);
}
