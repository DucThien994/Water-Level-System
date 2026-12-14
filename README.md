# IoT Dual-Core Water Level Monitoring System (ESP32)

ESP32 firmware that measures the water level in a tank with an ultrasonic sensor, raises HIGH/LOW level alarms, shows the level on an OLED and serves a live dashboard over the local Wi-Fi network.

[![Demo video](https://img.shields.io/badge/YouTube-Demo%20video-red?logo=youtube)](https://www.youtube.com/watch?v=W6BsUYRWWLE&t=59s)

Demo: https://www.youtube.com/watch?v=W6BsUYRWWLE&t=59s

## Features

- **Dual-core FreeRTOS layout**: network work on Core 0, real-time sensing and UI on Core 1 (see [Architecture](#architecture)).
- **Ultrasonic level measurement** with a 40 ms echo timeout, a 5-sample median filter against surface ripples, and range validation.
- **Alarms with hysteresis**: HIGH (overflow) and LOW (dry-run) thresholds drive an alarm LED and a transistor output.
- **Sensor fault detection**: 3 lost echoes in a row put the system in `FAULT` instead of reporting an empty tank.
- **OLED dashboard** (SH1106 128x64, I2C Fast-mode 400 kHz): level bar, %, level, distance, status, Wi-Fi RSSI, time.
- **Web dashboard**: page at `/`, live values polled every 500 ms (AJAX) from `/readings`.
- **NTP time** (UTC+7) and automatic Wi-Fi reconnect.

## Hardware

| Component | Signal | ESP32 GPIO | Note |
| :--- | :--- | :--- | :--- |
| Ultrasonic sensor (JSN-SR04M) | TRIG | 27 | 10 µs trigger pulse |
| | ECHO | 26 | echo pulse width = round-trip time |
| OLED 1.3" SH1106 128x64 | SDA | 33 | I2C, address 0x3C, 400 kHz |
| | SCL | 32 | |
| Alarm LED | out | 14 | on during HIGH/LOW, blinks on FAULT |
| Transistor (alarm output) | base | 13 | on during HIGH/LOW |
| Transistor emitter return | out | 12 | held LOW |

Tank geometry and thresholds are in `main.h`:

| Constant | Value |
| :--- | :--- |
| Sensor height above tank bottom | 150 cm |
| Max water depth | 130 cm |
| HIGH alarm | ≥ 115 cm |
| LOW alarm | ≤ 40 cm |
| Hysteresis | 2 cm |

## Architecture

```
            Core 0                                  Core 1 (Arduino loop)
 +------------------------------+        +----------------------------------------+
 | netTask (every 500 ms)       |        | every 500 ms:                           |
 |  - Wi-Fi reconnect (10 s)    |        |  - ultrasonic read (timeout 40 ms)      |
 |  - RSSI                      |        |  - median filter -> level, %            |
 |  - NTP sync (may block ~1 s) |        |  - status + alarm outputs               |
 +--------------+---------------+        |  - OLED frame                           |
                |   NetStatus            | always:                                 |
                +---- (mutex) ---------->|  - server.handleClient()  (/, /readings)|
                                         +----------------------------------------+
```

- NTP and reconnect calls can block, so they live on Core 0 and never delay sampling.
- The only data crossing cores (`NetStatus`: Wi-Fi state, RSSI, time) is copied under a FreeRTOS mutex.
- Telemetry for the web page is produced and served on Core 1, so it needs no lock.

### Level status logic

| Status | Condition | Alarm LED | Output (GPIO 13) |
| :--- | :--- | :--- | :--- |
| `NORMAL` | between thresholds | off | off |
| `HIGH` | level ≥ 115 cm (clears below 113 cm) | on | on |
| `LOW` | level ≤ 40 cm (clears above 42 cm) | on | on |
| `FAULT` | 3 consecutive lost or out-of-range echoes | blinking | off |

In `FAULT` the last good level is kept on screen. A lost echo is never treated as 0 cm, which would otherwise trigger a false dry-run alarm.

## Code structure

```
Water_Level.ino     setup()/loop() -> system_init()/system_loop()
main.h / main.cpp   pins, thresholds, task layout, status logic
Ultrasonic.*        sensor driver (wrap-safe timeout) + MedianFilter5
WIFI.*              Wi-Fi connection and non-blocking reconnect
NtpTime.*           NTP client -> DateTime
oled.*              SH1106 rendering
Website.*           HTTP server: dashboard page and /readings
secrets_example.h   template for Wi-Fi credentials
```

## Web endpoints

| Endpoint | Response |
| :--- | :--- |
| `/` | HTML dashboard |
| `/readings` | CSV `percent,ON|OFF,STATUS`, e.g. `62.3,OFF,NORMAL` |

## Build and flash

1. Arduino IDE 2.x with the **esp32** board package (Espressif), board **ESP32 Dev Module**.
2. Libraries (Library Manager): **Adafruit SH110X**, **Adafruit GFX Library**, **NTPClient** (Fabrice Weinberg).
3. The sketch folder must be named `Water_Level` to match `Water_Level.ino`.
4. Copy `secrets_example.h` to `secrets.h` and set your Wi-Fi SSID and password. `secrets.h` is git-ignored.
5. Upload, then open Serial Monitor at 115200 baud to see the IP address and live readings.

## Known limitations

- The echo is timed by polling, so one reading can occupy Core 1 for up to 40 ms. Interrupt-based capture (or RMT) would free the loop.
- Speed of sound is fixed at 343 m/s (about 20 °C); there is no temperature compensation.
- GPIO 13 is a single alarm output for both HIGH and LOW. A real pump controller would need separate start/stop logic.
- The dashboard loads fonts and icons from public CDNs, so the browser needs internet access for full styling.
