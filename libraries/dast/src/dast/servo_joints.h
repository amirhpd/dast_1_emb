// RC servos of joint_2..joint_6, moved toward their targets at a limited speed (non-blocking).
#pragma once

#include <Arduino.h>
#include <Servo.h>

#include "config.h"

class ServoJoints {
 public:
  // Attaches every servo and holds it at start_deg[i] (joint degrees).
  void begin(const float start_deg[cfg::NUM_SERVOS]);

  void setTargets(const float target_deg[cfg::NUM_SERVOS]);
  void setSpeed(float deg_per_s) { speed_ = deg_per_s; }

  // Call often. Every SERVO_TICK_MS it moves each servo one step toward its target.
  void update(uint32_t now_ms);

  bool atTarget() const;

 private:
  Servo servos_[cfg::NUM_SERVOS];
  float current_[cfg::NUM_SERVOS] = {};
  float target_[cfg::NUM_SERVOS] = {};
  float speed_ = cfg::SERVO_MAX_DEG_PER_S;
  uint32_t last_tick_ms_ = 0;

  void write(int i);
};
