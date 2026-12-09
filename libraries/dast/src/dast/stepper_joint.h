// joint_1: NEMA17 driven by a TMC2209 (STEP/DIR/EN), using AccelStepper (non-blocking).
#pragma once

#include <AccelStepper.h>
#include <Arduino.h>

#include "config.h"

class StepperJoint {
 public:
  StepperJoint();

  // Enables the driver and declares the current joint angle (from the encoder, or 0).
  void begin(float current_deg);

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
