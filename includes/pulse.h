#pragma once
#include <cmath>
#include "esphome/core/macros.h"

float pulse_factor(float min_b, uint32_t period_ms) {
  if (period_ms < 10) return 1.0f;
  uint32_t now = millis();
  float t = (float)(now % period_ms) / (float)period_ms;
  float phase = t * 2.0f * M_PI;
  return min_b + (1.0f - min_b) * 0.5f * (1.0f - cos(phase));
}

Color pulse_user_color(const Color &c) {
  float min_b = id(pulse_min_brightness).state / 100.0f;
  uint32_t period_ms = (uint32_t)(id(pulse_period).state * 1000.0f);
  float b = pulse_factor(min_b, period_ms);
  return Color((uint8_t)(c.r * b), (uint8_t)(c.g * b), (uint8_t)(c.b * b));
}

Color pulse_system_color(const Color &c, float min_b, uint32_t period_ms) {
  float b = pulse_factor(min_b, period_ms);
  return Color((uint8_t)(c.r * b), (uint8_t)(c.g * b), (uint8_t)(c.b * b));
}
