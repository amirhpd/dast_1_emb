#include "stepper_joint.h"

#include "config.h"

// enable = false: no pinMode() during static construction, before the core is up.
// begin() configures the pins through enableOutputs().
StepperJoint::StepperJoint()
    : stepper_(AccelStepper::DRIVER, cfg::STEP_PIN, cfg::DIR_PIN, 0, 0, false) {}

void StepperJoint::begin() {
  stepper_.setEnablePin(cfg::EN_PIN);
  // (direction, step, enable): TMC2209 EN is active LOW
  stepper_.setPinsInverted(cfg::STEPPER_DIR_INVERT, false, true);
  stepper_.setMinPulseWidth(2);  // us; TMC2209 needs > 100 ns
  stepper_.setAcceleration(cfg::STEPPER_ACCEL_DEG_PER_S2 * cfg::STEPS_PER_DEG);
  setSpeed(cfg::STEPPER_MAX_DEG_PER_S);
  stepper_.setCurrentPosition(0);
  stepper_.enableOutputs();
}

void StepperJoint::setCurrentDeg(float deg) {
  stepper_.setCurrentPosition(dast::degToSteps(deg, cfg::STEPS_PER_DEG));
}

void StepperJoint::setTarget(float deg) {
  stepper_.moveTo(dast::degToSteps(deg, cfg::STEPS_PER_DEG));
}

void StepperJoint::setSpeed(float deg_per_s) {
  stepper_.setMaxSpeed(deg_per_s * cfg::STEPS_PER_DEG);
}
