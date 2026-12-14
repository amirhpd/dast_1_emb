// Bring-up test: joint_1 (base) only. NEMA17 + TMC2209 and its AS5600 encoder.
//
// Uses the same pins and code as the main firmware (libraries/dast). The target angle comes from
// a potentiometer instead of the serial port:
//   potentiometer outer legs -> 3.3 V and GND, middle leg (wiper) -> A2
//   full knob travel = -90 .. +90 deg
//
// Safety: after power-on the motor holds still until you turn the knob to the joint's current
// angle (within ARM_WINDOW_DEG). Only then does it start to follow the knob.
//
// Output on Serial1 (D0/D1 -> USB-UART, 115200 baud), a few lines per second:
//   knob=<deg> target=<deg> stepper=<deg> enc=<deg> raw=<0..4095>
// enc/raw show "--" if the encoder or its magnet cannot be read. Until joint_1's encoder is
// calibrated (ENC_ZERO_RAW[0] in config.h), enc is offset from the joint angle.
//
// Calibration: with 12 V OFF (board on USB-C, motor free), turn the base by hand to the pose RViz
// shows for joint_1 = 0, read raw=..., put it in ENC_ZERO_RAW[0], set ENC_CALIBRATED[0] = true.
//
// Build and upload from this folder:  arduino-cli compile .  /  arduino-cli upload -p <port> .

#include <Arduino.h>
#include <math.h>

#include <dast.h>
#include <dast/config.h>
#include <dast/core/joint_math.h>
#include <dast/encoders.h>
#include <dast/stepper_joint.h>

constexpr int POT_PIN = A2;
constexpr int POT_BITS = 12;
constexpr uint32_t POT_PERIOD_MS = 20;
constexpr float POT_FILTER = 0.2f;        // smoothing: 0..1, smaller = smoother but slower
constexpr float POT_DEADBAND_DEG = 1.0f;  // knob changes smaller than this are ignored
constexpr float ARM_WINDOW_DEG = 5.0f;
constexpr uint32_t PRINT_PERIOD_MS = 250;  // each print pauses the stepper briefly: keep it rare
constexpr uint8_t ENC_CH = 0;              // mux channel of joint_1

static Encoders encoders;
static StepperJoint stepper;
static float knob_deg = 0.0f;  // filtered knob angle
static float target_deg = 0.0f;
static bool armed = false;

static float readKnobDeg() {
  const float full_scale = static_cast<float>((1 << POT_BITS) - 1);
  const float frac = analogRead(POT_PIN) / full_scale;
  return cfg::JOINT_MIN_DEG + frac * (cfg::JOINT_MAX_DEG - cfg::JOINT_MIN_DEG);
}

static bool readEncoder(uint16_t& raw, float& deg) {
  raw = 0;
  if (!encoders.magnetOk(ENC_CH) || !encoders.readRaw(ENC_CH, raw)) return false;
  deg = dast::rawToDeg(raw, cfg::ENC_ZERO_RAW[ENC_CH], cfg::ENC_DIR[ENC_CH]);
  return true;
}

static void updateKnob() {
  knob_deg += POT_FILTER * (readKnobDeg() - knob_deg);

  if (!armed) {
    if (fabsf(knob_deg - target_deg) <= ARM_WINDOW_DEG) {  // target_deg = clamped start
      armed = true;
      HOST_SERIAL.println("# armed: the base now follows the knob");
    }
    return;
  }
  if (fabsf(knob_deg - target_deg) >= POT_DEADBAND_DEG) {
    target_deg = knob_deg;
    stepper.setTarget(target_deg);
  }
}

static void printStatus() {
  uint16_t raw;
  float enc_deg = 0.0f;
  const bool enc_ok = readEncoder(raw, enc_deg);

  HOST_SERIAL.print("knob=");
  HOST_SERIAL.print(knob_deg, 1);
  HOST_SERIAL.print(" target=");
  HOST_SERIAL.print(target_deg, 1);
  HOST_SERIAL.print(" stepper=");
  HOST_SERIAL.print(stepper.currentDeg(), 1);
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
  analogReadResolution(POT_BITS);
  HOST_SERIAL.println("# bringup/base: joint_1 stepper + encoder, target from the knob on A2");

  if (!encoders.begin()) HOST_SERIAL.println("# warning: TCA9548A not responding");

  // Enable the driver first: the rotor snaps a few degrees when energised. Measure after that,
  // so the step counter matches where the base really is.
  stepper.begin();
  delay(cfg::STEPPER_SETTLE_MS);

  // Start angle: from the encoder once it is calibrated, otherwise assume the base is at 0 deg.
  float start_deg = 0.0f;
  uint16_t raw;
  float enc_deg;
  if (cfg::ENC_CALIBRATED[ENC_CH] && readEncoder(raw, enc_deg)) {
    start_deg = enc_deg;
  } else {
    HOST_SERIAL.println("# start angle not measured: assuming the base is at 0 deg");
  }
  stepper.setCurrentDeg(start_deg);
  // The knob only reaches -90..90: arm at the nearest reachable angle.
  target_deg = dast::clampf(start_deg, cfg::JOINT_MIN_DEG, cfg::JOINT_MAX_DEG);
  knob_deg = readKnobDeg();

  HOST_SERIAL.print("# turn the knob to ");
  HOST_SERIAL.print(target_deg, 1);
  HOST_SERIAL.println(" deg to start");
}

void loop() {
  static uint32_t last_pot_ms = 0;
  static uint32_t last_print_ms = 0;

  stepper.run();

  const uint32_t now = millis();
  if (now - last_pot_ms >= POT_PERIOD_MS) {
    last_pot_ms = now;
    updateKnob();
  }
  if (now - last_print_ms >= PRINT_PERIOD_MS) {
    last_print_ms = now;
    printStatus();
  }
}
