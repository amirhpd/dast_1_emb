#include "joint_math.h"

namespace dast {

float clampf(float v, float lo, float hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

static long roundToLong(float v) {
  return v >= 0.0f ? static_cast<long>(v + 0.5f) : -static_cast<long>(-v + 0.5f);
}

uint16_t degToServoUs(float joint_deg, const ServoCal& cal) {
  const float servo_deg = cal.range_deg / 2.0f + cal.dir * joint_deg + cal.zero_offset_deg;
  const float us_per_deg = static_cast<float>(cal.max_us - cal.min_us) / cal.range_deg;
  const float us = clampf(cal.min_us + servo_deg * us_per_deg, cal.min_us, cal.max_us);
  return static_cast<uint16_t>(roundToLong(us));
}

long degToSteps(float joint_deg, float steps_per_deg) {
  return roundToLong(joint_deg * steps_per_deg);
}

float stepsToDeg(long steps, float steps_per_deg) {
  return static_cast<float>(steps) / steps_per_deg;
}

float rawToDeg(uint16_t raw, uint16_t zero_raw, int8_t dir) {
  int diff = static_cast<int>(raw & 0x0FFF) - static_cast<int>(zero_raw & 0x0FFF);
  // wrap to [-2048, 2047] so the joint angle is continuous around zero
  if (diff >= 2048) diff -= 4096;
  if (diff < -2048) diff += 4096;
  return dir * diff * (360.0f / 4096.0f);
}

float stepToward(float cur, float target, float max_step) {
  if (target > cur + max_step) return cur + max_step;
  if (target < cur - max_step) return cur - max_step;
  return target;
}

}  // namespace dast
