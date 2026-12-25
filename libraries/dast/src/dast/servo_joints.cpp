#include "servo_joints.h"

void ServoJoints::begin(const float start_deg[cfg::NUM_SERVOS], uint8_t mask) {
  mask_ = mask;
  for (int i = 0; i < cfg::NUM_SERVOS; i++) {
    const dast::ServoCal& cal = cfg::SERVO_CAL[i];
    current_[i] = start_deg[i];
    target_[i] = start_deg[i];
    if (!used(i)) continue;
    // On Zephyr the Servo library makes the pulses in software (4 us timer interrupt) and does not
    // clamp writeMicroseconds(); degToServoUs() clamps to [min_us, max_us] instead.
    // No pulse is output until the first write below, so nothing moves at attach.
    servos_[i].attach(cal.pin, cal.min_us, cal.max_us);
    write(i);
  }
  last_tick_ms_ = millis();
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
  servos_[i].writeMicroseconds(dast::degToServoUs(current_[i], cfg::SERVO_CAL[i]));
}
