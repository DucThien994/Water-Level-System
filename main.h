#ifndef MAIN_H
#define MAIN_H

// ---------------- Tank geometry (cm) ----------------
#define SENSOR_HEIGHT_CM      150.0f  // sensor face to tank bottom
#define TANK_MAX_DEPTH_CM     130.0f  // maximum water depth

// ---------------- Alarm thresholds (cm of water) ----------------
#define HIGH_WATER_LEVEL_CM   115.0f  // overflow alarm
#define LOW_WATER_LEVEL_CM     40.0f  // dry-run alarm
#define ALARM_HYSTERESIS_CM     2.0f  // avoids alarm chatter on a rippling surface

// ---------------- Sensor fault handling ----------------
#define SENSOR_FAULT_COUNT        3   // consecutive failed readings before SENSOR FAULT

// ---------------- Timing ----------------
#define SAMPLE_PERIOD_MS        500   // ultrasonic sample + OLED refresh period (Core 1)
#define NET_TASK_PERIOD_MS      500   // Wi-Fi / NTP task period (Core 0)
#define WIFI_RETRY_PERIOD_MS  10000   // minimum time between reconnect attempts
#define WIFI_BOOT_TIMEOUT_MS  10000   // first connection attempt in setup()

// ---------------- Pins (ESP32 GPIO) ----------------
#define TRIG_PIN        27   // ultrasonic TRIG
#define ECHO_PIN        26   // ultrasonic ECHO
#define ALERT_LED_PIN   14   // alarm LED
#define OUTPUT_PIN      13   // transistor base: alarm output
#define EMITTER_PIN     12   // held LOW: return path for the transistor emitter
#define SDA_PIN         33   // OLED I2C SDA
#define SCL_PIN         32   // OLED I2C SCL

void system_init();
void system_loop();

#endif
