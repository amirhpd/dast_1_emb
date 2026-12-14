// joint_1: NEMA17 driven by a TMC2209 (STEP/DIR/EN), using AccelStepper (non-blocking).
#pragma once

#include <AccelStepper.h>
#include <Arduino.h>

#include "config.h"

class StepperJoint {
 public:
  StepperJoint();

  // Configures and enables the driver; the step counter starts at 0 deg. Enabling makes the rotor
  // snap by a few degrees, so wait cfg::STEPPER_SETTLE_MS, then measure the angle and call
  // setCurrentDeg().
  void begin();

  // Declares where the joint is now (from the encoder, or 0), without moving it.
  void setCurrentDeg(float deg);

  void setTarget(float deg);
  void setSpeed(float deg_per_s);

  // Call on every loop pass: makes at most one step.
  void run() { stepper_.run(); }

  bool atTarget() { return stepper_.distanceToGo() == 0; }

  // Where the stepper believes the joint is (counted steps, not measured).
  float currentDeg() { return dast::stepsToDeg(stepper_.currentPosition(), cfg::STEPS_PER_DEG); }

 private:
  AccelStepper stepper_;
};
