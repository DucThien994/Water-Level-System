#include "Ultrasonic.h"

Ultrasonic::Ultrasonic(uint8_t trig, uint8_t echo) : trigPin(trig), echoPin(echo) {}

void Ultrasonic::begin() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  digitalWrite(trigPin, LOW);
  delay(100);
  Serial.println("Ultrasonic sensor initialized");
}

bool Ultrasonic::readDistanceCm(float &distanceCm) {
  // 10 us trigger pulse
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Timeouts compare elapsed time with unsigned subtraction, so they stay
  // correct when the 32-bit micros() counter wraps (every ~71.6 minutes).
  const uint32_t waitStart = micros();
  while (digitalRead(echoPin) == LOW) {
    if ((uint32_t)(micros() - waitStart) >= ECHO_TIMEOUT_US) return false;  // no echo started
  }

  const uint32_t echoStart = micros();
  while (digitalRead(echoPin) == HIGH) {
    if ((uint32_t)(micros() - echoStart) >= ECHO_TIMEOUT_US) return false;  // echo never ended
  }
  const uint32_t durationUs = micros() - echoStart;

  // distance = (speed of sound * round-trip time) / 2, with 0.0343 cm/us at ~20 C
  const float distance = durationUs * 0.0343f / 2.0f;
  if (distance < MIN_DISTANCE_CM || distance > MAX_DISTANCE_CM) return false;

  distanceCm = distance;
  return true;
}

float MedianFilter5::update(float sample) {
  window[next] = sample;
  next = (next + 1) % SIZE;
  if (count < SIZE) count++;

  // Insertion sort on a copy: at most 5 elements, cheap and deterministic.
  float sorted[SIZE];
  for (uint8_t i = 0; i < count; i++) {
    float v = window[i];
    int8_t j = (int8_t)i - 1;
    while (j >= 0 && sorted[j] > v) {
      sorted[j + 1] = sorted[j];
      j--;
    }
    sorted[j + 1] = v;
  }
  return sorted[count / 2];
}
