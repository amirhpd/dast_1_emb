// RC servos of joint_2..joint_6, moved toward their targets at a limited speed (non-blocking).
#pragma once

#include <Arduino.h>
#include <Servo.h>

#include "config.h"

class ServoJoints {
 public:
  static constexpr uint8_t ALL_SERVOS = (1u << cfg::NUM_SERVOS) - 1;

  // Attaches the servos selected by mask (bit i = SERVO_CAL[i], i.e. joint_(i+2)) and holds each
  // at start_deg[i] (joint degrees). Servos not in mask are never driven: bring-up tests use this
  // so servos wired later stay untouched.
  void begin(const float start_deg[cfg::NUM_SERVOS], uint8_t mask = ALL_SERVOS);

  void setTargets(const float target_deg[cfg::NUM_SERVOS]);
  void setSpeed(float deg_per_s) { speed_ = deg_per_s; }

  // Call often. Every SERVO_TICK_MS it moves each servo one step toward its target.
  void update(uint32_t now_ms);

  bool atTarget() const;

  float currentDeg(int i) const { return current_[i]; }
  uint16_t currentUs(int i) const { return dast::degToServoUs(current_[i], cfg::SERVO_CAL[i]); }

 private:
  Servo servos_[cfg::NUM_SERVOS];
  float current_[cfg::NUM_SERVOS] = {};
  float target_[cfg::NUM_SERVOS] = {};
  float speed_ = cfg::SERVO_MAX_DEG_PER_S;
  uint32_t last_tick_ms_ = 0;
  uint8_t mask_ = 0;

  bool used(int i) const { return (mask_ >> i) & 1u; }

  void write(int i);
};
