// Bring-up test: one servo joint (joint_2, shoulder: DS51150, 270 deg, 12 V) and its AS5600.
//
// Uses the same pins and code as the main firmware (libraries/dast): ServoJoints drives only this
// joint's servo (hardware timer PWM, see servo_pwm.h), Encoders reads its encoder. The target angle comes from the potentiometer on A2
// (dast/bringup_knob.h): full knob travel = -90 .. +90 deg. The TMC2209 is kept disabled (EN
// high), so the base is unpowered during this test even if its circuit is still connected.
// For another servo joint, copy this folder (bringup/joint_<n>/joint_<n>.ino) and change JOINT_NUM.
//
// Safety: after power-on the servo holds its start angle until you turn the knob to it (within
// Knob::ARM_WINDOW_DEG). Only then does it follow the knob. Until the joint's encoder is
// calibrated, the start angle is not measured: the servo jumps to 0 deg at power-up.
//
// Output on Serial1 (D0/D1 -> USB-UART, 115200 baud), a few lines per second:
//   knob=<deg> target=<deg> servo=<deg> us=<pulse> enc=<deg> raw=<0..4095>
// servo/us = what the servo is commanded now; enc = the measured joint angle (meaningful only
// once calibrated); enc/raw show "--" if the encoder or its magnet cannot be read.
//
// Calibration (all values in libraries/dast/src/dast/config.h; the servo is too stiff to turn by
// hand, so do it powered, with the knob, and compare with `ros2 launch description
// display.launch.py` in dast_1):
//   1. First power-up: the servo goes to 0 deg (its middle, 1500 us). Mount the horn/arm so the
//      joint is roughly at the RViz pose for this joint = 0.
//   2. Servo direction: turning the knob up must move the joint the way RViz moves when the joint
//      value increases. If not, set SERVO_CAL[i].dir = -1.
//   3. Servo zero: turn the knob until the joint is exactly at the RViz zero pose. Set
//      SERVO_CAL[i].zero_offset_deg = dir * target (add it to the old value if it was not 0).
//   4. Encoder: re-upload, set the knob back to that pose (now target = 0), read raw=... and put it
//      in ENC_ZERO_RAW[j]. If enc decreases when the knob goes up, set ENC_DIR[j] = -1. Set
//      ENC_CALIBRATED[j] = true.
//   5. Check: re-upload. At rest, enc should match servo within about 2 deg across -90..90. If the
//      gap grows with the angle, the servo's scale is off: adjust range_deg or min_us/max_us.
//   (i = JOINT_NUM - 2 in SERVO_CAL, j = JOINT_NUM - 1 in the ENC_* arrays.)
//
// Build and upload from this folder:  arduino-cli compile .  /  arduino-cli upload -p <port> .

#include <Arduino.h>

#include <dast.h>
#include <dast/bringup_knob.h>
#include <dast/config.h>
#include <dast/core/joint_math.h>
#include <dast/encoders.h>
#include <dast/servo_joints.h>

constexpr int JOINT_NUM = 2;  // the joint under test: 2..6
static_assert(JOINT_NUM >= 2 && JOINT_NUM <= cfg::NUM_JOINTS, "JOINT_NUM must be a servo joint");
constexpr int SERVO_IDX = JOINT_NUM - 2;  // index in SERVO_CAL and ServoJoints
constexpr uint8_t ENC_CH = JOINT_NUM - 1;  // mux channel and index in the ENC_* arrays
constexpr uint32_t PRINT_PERIOD_MS = 250;

static Encoders encoders;
static ServoJoints servos;
static Knob knob;

static bool readEncoder(uint16_t& raw, float& deg) {
  raw = 0;
  if (!encoders.magnetOk(ENC_CH) || !encoders.readRaw(ENC_CH, raw)) return false;
  deg = dast::rawToDeg(raw, cfg::ENC_ZERO_RAW[ENC_CH], cfg::ENC_DIR[ENC_CH]);
  return true;
}

static void printStatus() {
  uint16_t raw;
  float enc_deg = 0.0f;
  const bool enc_ok = readEncoder(raw, enc_deg);

  HOST_SERIAL.print("knob=");
  HOST_SERIAL.print(knob.deg(), 1);
  HOST_SERIAL.print(" target=");
  HOST_SERIAL.print(knob.target(), 1);
  HOST_SERIAL.print(" servo=");
  HOST_SERIAL.print(servos.currentDeg(SERVO_IDX), 1);
  HOST_SERIAL.print(" us=");
  HOST_SERIAL.print(servos.currentUs(SERVO_IDX));
  if (enc_ok) {
    HOST_SERIAL.print(" enc=");
    HOST_SERIAL.print(enc_deg, 1);
    HOST_SERIAL.print(" raw=");
    HOST_SERIAL.println(raw);
  } else {
    HOST_SERIAL.println(" enc=-- raw=--");
  }
}

void setup() {
  HOST_SERIAL.begin(cfg::HOST_BAUD);
  HOST_SERIAL.print("# bringup/joint_");
  HOST_SERIAL.print(JOINT_NUM);
  HOST_SERIAL.println(": servo + encoder, target from the knob on A2");

  // Keep the base's TMC2209 off (EN is active LOW), in case its circuit is still connected.
  pinMode(cfg::EN_PIN, OUTPUT);
  digitalWrite(cfg::EN_PIN, HIGH);

  if (!encoders.begin()) HOST_SERIAL.println("# warning: TCA9548A not responding");

  // Start angle: from the encoder once it is calibrated, otherwise assume the joint is at 0 deg.
  float start_deg = 0.0f;
  uint16_t raw;
  float enc_deg;
  if (cfg::ENC_CALIBRATED[ENC_CH] && readEncoder(raw, enc_deg)) {
    start_deg = enc_deg;
  } else {
    HOST_SERIAL.println("# start angle not measured: the servo goes to 0 deg now");
  }
  // A servo cannot be told where it is: it is commanded to the start angle, which it already
  // holds once the encoder is calibrated. Its range is the joint limits.
  start_deg = dast::clampf(start_deg, cfg::JOINT_MIN_DEG, cfg::JOINT_MAX_DEG);
  float start[cfg::NUM_SERVOS] = {};
  start[SERVO_IDX] = start_deg;
  if (!servos.begin(start, 1u << SERVO_IDX)) {  // only this joint's servo is driven
    HOST_SERIAL.println("# error: servo PWM setup failed: the servo gets no pulses");
  }
  knob.begin(start_deg, "the joint");

  HOST_SERIAL.print("# turn the knob to ");
  HOST_SERIAL.print(knob.target(), 1);
  HOST_SERIAL.println(" deg to start");
}

void loop() {
  static uint32_t last_print_ms = 0;

  const uint32_t now = millis();
  if (knob.update(now)) {
    float targets[cfg::NUM_SERVOS] = {};  // other servos are not driven, their values are unused
    targets[SERVO_IDX] = knob.target();
    servos.setTargets(targets);
  }
  servos.update(now);

  if (now - last_print_ms >= PRINT_PERIOD_MS) {
    last_print_ms = now;
    printStatus();
  }
}
