#include "servo_joints.h"

bool ServoJoints::begin(const float start_deg[cfg::NUM_SERVOS], uint8_t mask) {
  mask_ = mask;
  int pins[cfg::NUM_SERVOS];
  uint16_t start_us[cfg::NUM_SERVOS];
  int n = 0;
  for (int i = 0; i < cfg::NUM_SERVOS; i++) {
    current_[i] = start_deg[i];
    target_[i] = start_deg[i];
    if (!used(i)) continue;
    // degToServoUs() clamps to the servo's [min_us, max_us].
    pins[n] = cfg::SERVO_CAL[i].pin;
    start_us[n] = dast::degToServoUs(start_deg[i], cfg::SERVO_CAL[i]);
    n++;
  }
  last_tick_ms_ = millis();
  return pwm_.begin(pins, start_us, n);
}

void ServoJoints::setTargets(const float target_deg[cfg::NUM_SERVOS]) {
  for (int i = 0; i < cfg::NUM_SERVOS; i++) {
    if (used(i)) target_[i] = target_deg[i];
  }
}

void ServoJoints::update(uint32_t now_ms) {
  const uint32_t dt = now_ms - last_tick_ms_;
  if (dt < cfg::SERVO_TICK_MS) return;
  last_tick_ms_ = now_ms;
  const float max_step = speed_ * dt / 1000.0f;
  for (int i = 0; i < cfg::NUM_SERVOS; i++) {
    if (!used(i) || current_[i] == target_[i]) continue;
    current_[i] = dast::stepToward(current_[i], target_[i], max_step);
    write(i);
  }
}

bool ServoJoints::atTarget() const {
  for (int i = 0; i < cfg::NUM_SERVOS; i++) {
    if (used(i) && current_[i] != target_[i]) return false;
  }
  return true;
}

void ServoJoints::write(int i) {
  pwm_.write(cfg::SERVO_CAL[i].pin, dast::degToServoUs(current_[i], cfg::SERVO_CAL[i]));
}
