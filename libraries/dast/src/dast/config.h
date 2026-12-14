// All pins, calibration values and tuning constants. Hardware is Arduino UNO Q (MCU side).
// The wiring table is in README.md: change both together.
#pragma once

#include "core/joint_math.h"
#include "core/protocol.h"

namespace cfg {

// ---------------------------------------------------------------- host link
// The ROS PC talks to D0/D1 (USART1) through a USB-UART (the DAPLink's virtual serial port).
// In the arduino:zephyr core, Serial1 = usart1 = D0/D1 ('Serial' is the Linux router link).
// usart1 is also the Zephyr console: boot messages and system errors appear on this line too.
#define HOST_SERIAL Serial1
constexpr unsigned long HOST_BAUD = 115200;
constexpr uint32_t MSG_IDLE_MS = 3;  // silence that ends a message (host sends no terminator)

// ---------------------------------------------------------------- joints
constexpr int NUM_JOINTS = dast::NUM_JOINTS;  // joint_1 = stepper, joint_2..6 = servos
constexpr int NUM_SERVOS = NUM_JOINTS - 1;
constexpr int JOINT_MIN_DEG = -90;            // same limits as the dast_1 URDF
constexpr int JOINT_MAX_DEG = 90;

// ---------------------------------------------------------------- joint_1: NEMA17 + TMC2209
// TMC2209 in standalone mode: MS1 = MS2 = 3V3 (1/16 microstep), PDN_UART = GND.
constexpr int STEP_PIN = 2;
constexpr int DIR_PIN = 4;
constexpr int EN_PIN = 7;  // active LOW
constexpr float MOTOR_STEPS_PER_REV = 200.0f;
constexpr float MICROSTEPS = 16.0f;
constexpr float GEAR_RATIO = 1.0f;  // direct drive
constexpr float STEPS_PER_DEG = MOTOR_STEPS_PER_REV * MICROSTEPS * GEAR_RATIO / 360.0f;
constexpr bool STEPPER_DIR_INVERT = false;  // flip if joint_1 turns the wrong way
constexpr float STEPPER_MAX_DEG_PER_S = 90.0f;
constexpr float STEPPER_ACCEL_DEG_PER_S2 = 180.0f;
constexpr float STEPPER_BOOT_DEG_PER_S = 20.0f;
// When the driver is enabled, the rotor snaps to the driver's starting phase (a few degrees).
// Wait this long after enabling before reading the encoder to set the step counter.
constexpr uint32_t STEPPER_SETTLE_MS = 200;

// ---------------------------------------------------------------- joint_2..6: RC servos
// The Servo library makes pulses in software (4 us resolution, about 0.5 deg on a 270 deg servo),
// so any digital pin works; the ~ pins are kept free of other uses. Pulse range 500..2500 us is
// the usual default: check each servo's
// datasheet and narrow it if a servo hums or hits its end stop.
// {pin, min_us, max_us, range_deg, dir, zero_offset_deg}   -- all need calibration on the arm
static constexpr dast::ServoCal SERVO_CAL[NUM_SERVOS] = {
    {3, 500, 2500, 270.0f, 1, 0.0f},   // joint_2  DS51150 (12 V)
    {5, 500, 2500, 270.0f, 1, 0.0f},   // joint_3  DS51150 (12 V)
    {6, 500, 2500, 270.0f, 1, 0.0f},   // joint_4  DS3240
    {9, 500, 2500, 180.0f, 1, 0.0f},   // joint_5  MG996R
    {10, 500, 2500, 180.0f, 1, 0.0f},  // joint_6  MG996R
};
constexpr float SERVO_MAX_DEG_PER_S = 90.0f;
constexpr float SERVO_BOOT_DEG_PER_S = 20.0f;
constexpr uint32_t SERVO_TICK_MS = 10;

// ---------------------------------------------------------------- encoders
// AS5600 on each joint, behind a TCA9548A on Wire (SDA/SCL header pins).
// Channel i of the mux = joint_(i+1).
constexpr uint8_t TCA_ADDR = 0x70;  // A0..A2 = GND
constexpr int TCA_RESET_PIN = 8;    // active LOW; set to -1 if not wired
constexpr uint32_t I2C_CLOCK_HZ = 100000;

// Per joint: set to true only after measuring ENC_ZERO_RAW and ENC_DIR for that joint (see
// README, "Calibration"). A joint that is not calibrated does not use its encoder at boot: the
// firmware assumes it is at 0 deg, so place it in the home pose before power-on.
static constexpr bool ENC_CALIBRATED[NUM_JOINTS] = {true, false, false, false, false, false};
// Raw AS5600 reading (0..4095) with the joint at 0 deg (the RViz zero pose), and the sign that
// makes the encoder angle grow in the same direction as the joint angle.
static constexpr uint16_t ENC_ZERO_RAW[NUM_JOINTS] = {15, 0, 0, 0, 0, 0};
static constexpr int8_t ENC_DIR[NUM_JOINTS] = {-1, 1, 1, 1, 1, 1};  // joint_1 measured: -1

}  // namespace cfg
