#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <Arduino.h>

// Driver for JSN-SR04M / HC-SR04 style ultrasonic sensors.
class Ultrasonic {
public:
  Ultrasonic(uint8_t trig, uint8_t echo);
  void begin();

  // Triggers one measurement. Returns true and writes the distance (cm)
  // on success; returns false on a lost echo (timeout) or an out-of-range result.
  bool readDistanceCm(float &distanceCm);

private:
  static constexpr uint32_t ECHO_TIMEOUT_US = 40000;  // ~6.8 m round trip, beyond sensor range
  static constexpr float MIN_DISTANCE_CM = 2.0f;
  static constexpr float MAX_DISTANCE_CM = 400.0f;

  uint8_t trigPin;
  uint8_t echoPin;
};

// Sliding-window median of the last 5 valid samples.
// Rejects single-sample spikes caused by surface ripples or stray echoes.
class MedianFilter5 {
public:
  float update(float sample);
  void reset() { count = 0; next = 0; }

private:
  static constexpr uint8_t SIZE = 5;
  float window[SIZE];
  uint8_t count = 0;
  uint8_t next = 0;
};

#endif
