// Bring-up tests only: a potentiometer on A2 gives the target angle instead of the serial port.
//   potentiometer outer legs -> 3.3 V and GND, middle leg (wiper) -> A2
//   full knob travel = JOINT_MIN_DEG .. JOINT_MAX_DEG (-90 .. +90)
//
// Safety: the knob is "armed" only once it is turned to the joint's current angle (within
// ARM_WINDOW_DEG). Before that, update() never returns a new target, so the joint holds still
// instead of swinging to wherever the knob happens to be at power-on.
#pragma once

#include <Arduino.h>
#include <math.h>

#include "config.h"

class Knob {
 public:
  static constexpr int PIN = A2;
  static constexpr int BITS = 12;
  static constexpr uint32_t PERIOD_MS = 20;
  static constexpr float FILTER = 0.2f;        // smoothing: 0..1, smaller = smoother but slower
  static constexpr float DEADBAND_DEG = 1.0f;  // knob changes smaller than this are ignored
  static constexpr float ARM_WINDOW_DEG = 5.0f;

  // start_deg: the joint's angle now. The knob arms at that angle, clamped to the knob's range.
  // what: the name used in the "# armed: <what> now follows the knob" message.
  void begin(float start_deg, const char* what) {
    analogReadResolution(BITS);
    what_ = what;
    target_ = dast::clampf(start_deg, cfg::JOINT_MIN_DEG, cfg::JOINT_MAX_DEG);
    deg_ = readDeg();
    armed_ = false;
    last_ms_ = millis();
  }

  // Call often. Returns true when there is a new target (armed, and moved past the deadband).
  bool update(uint32_t now_ms) {
    if (now_ms - last_ms_ < PERIOD_MS) return false;
    last_ms_ = now_ms;
    deg_ += FILTER * (readDeg() - deg_);

    if (!armed_) {
      if (fabsf(deg_ - target_) <= ARM_WINDOW_DEG) {
        armed_ = true;
        HOST_SERIAL.print("# armed: ");
        HOST_SERIAL.print(what_);
        HOST_SERIAL.println(" now follows the knob");
      }
      return false;
    }
    if (fabsf(deg_ - target_) < DEADBAND_DEG) return false;
    target_ = deg_;
    return true;
  }

  float deg() const { return deg_; }        // filtered knob angle
  float target() const { return target_; }  // arming angle until armed, then the knob target
  bool armed() const { return armed_; }

 private:
  const char* what_ = "";
  float deg_ = 0.0f;
  float target_ = 0.0f;
  bool armed_ = false;
  uint32_t last_ms_ = 0;

  static float readDeg() {
    const float full_scale = static_cast<float>((1 << BITS) - 1);
    const float frac = analogRead(PIN) / full_scale;
    return cfg::JOINT_MIN_DEG + frac * (cfg::JOINT_MAX_DEG - cfg::JOINT_MIN_DEG);
  }
};
