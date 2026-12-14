// Pure joint math: no Arduino headers, so it can be unit-tested on the PC (tests/).
#pragma once

#include <stdint.h>

namespace dast {

// Calibration of one RC servo joint.
struct ServoCal {
  int pin;                // Arduino pin number of the signal wire
  uint16_t min_us;        // pulse width at one end of travel
  uint16_t max_us;        // pulse width at the other end of travel
  float range_deg;        // travel between min_us and max_us (180 or 270)
  int8_t dir;             // +1 or -1: flips the joint direction
  float zero_offset_deg;  // trim, in servo degrees, so that joint 0 deg is the mechanical zero
};

float clampf(float v, float lo, float hi);

// Joint angle in degrees (0 = home, ROS convention) -> servo pulse width in microseconds.
// Joint 0 deg is the middle of the servo travel, plus zero_offset_deg. Clamped to [min_us, max_us].
uint16_t degToServoUs(float joint_deg, const ServoCal& cal);

// Joint angle in degrees -> absolute stepper position in steps (rounded).
long degToSteps(float joint_deg, float steps_per_deg);

// Stepper position in steps -> joint angle in degrees.
float stepsToDeg(long steps, float steps_per_deg);

// AS5600 12-bit raw angle (0..4095) -> joint angle in degrees in [-180, 180).
// zero_raw is the raw reading at joint 0 deg; dir (+1/-1) matches the joint direction.
float rawToDeg(uint16_t raw, uint16_t zero_raw, int8_t dir);

// Moves cur toward target by at most max_step (max_step >= 0). Returns the new value.
float stepToward(float cur, float target, float max_step);

}  // namespace dast
