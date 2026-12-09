// DAST-1 firmware: 6-DOF arm on an Arduino UNO Q (MCU side only).
//
// joint_1: NEMA17 + TMC2209.  joint_2..6: RC servos.  AS5600 encoders on every joint via a
// TCA9548A. The ROS host (dast_1 hw_interface) sends 6 integer degrees; the protocol is in
// libraries/dast/src/dast/core/protocol.h, pins and calibration in
// libraries/dast/src/dast/config.h.

#include <Arduino.h>

#include <dast.h>  // local library in libraries/dast (see sketch.yaml)
#include <dast/config.h>
#include <dast/core/joint_math.h>
#include <dast/core/protocol.h>
#include <dast/encoders.h>
#include <dast/servo_joints.h>
#include <dast/stepper_joint.h>

static Encoders encoders;
static ServoJoints servos;
static StepperJoint stepper;
static dast::LineAssembler assembler(cfg::MSG_IDLE_MS);

static int last_cmd[cfg::NUM_JOINTS] = {};  // echoed in the F reply
static bool reply_pending = false;

static void setLed(bool on) {
#ifdef LED_BUILTIN
  digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
#else
  (void)on;
#endif
}

static void sendLine(const char* line) {
  HOST_SERIAL.print(line);
  HOST_SERIAL.print("\r\n");
}

static bool allAtTarget() { return stepper.atTarget() && servos.atTarget(); }

// Reads every encoder. ok[j] is false if joint j could not be read or has no magnet.
static void readJointAngles(float deg[cfg::NUM_JOINTS], uint16_t raw[cfg::NUM_JOINTS],
                            bool ok[cfg::NUM_JOINTS]) {
  for (int j = 0; j < cfg::NUM_JOINTS; j++) {
    raw[j] = 0;
    ok[j] = encoders.magnetOk(j) && encoders.readRaw(j, raw[j]);
    deg[j] = ok[j] ? dast::rawToDeg(raw[j], cfg::ENC_ZERO_RAW[j], cfg::ENC_DIR[j]) : 0.0f;
  }
}

static void dumpEncoders() {
  float deg[cfg::NUM_JOINTS];
  uint16_t raw[cfg::NUM_JOINTS];
  bool ok[cfg::NUM_JOINTS];
  readJointAngles(deg, raw, ok);

  int raw_or_err[cfg::NUM_JOINTS];
  for (int j = 0; j < cfg::NUM_JOINTS; j++) raw_or_err[j] = ok[j] ? raw[j] : -1;

  char line[96];
  if (dast::formatTenths('E', deg, cfg::NUM_JOINTS, line, sizeof(line))) sendLine(line);
  if (dast::formatInts('R', raw_or_err, cfg::NUM_JOINTS, line, sizeof(line))) sendLine(line);
}

static void handleMessage(const char* msg) {
  const dast::Command cmd = dast::parseCommand(msg, cfg::JOINT_MIN_DEG, cfg::JOINT_MAX_DEG);
  switch (cmd.type) {
    case dast::CmdType::Move: {
      float servo_targets[cfg::NUM_SERVOS];
      for (int i = 0; i < cfg::NUM_SERVOS; i++) servo_targets[i] = cmd.deg[i + 1];
      stepper.setTarget(cmd.deg[0]);
      servos.setTargets(servo_targets);
      for (int j = 0; j < cfg::NUM_JOINTS; j++) last_cmd[j] = cmd.deg[j];
      reply_pending = true;
      break;
    }
    case dast::CmdType::EncoderDump:
      dumpEncoders();
      break;
    case dast::CmdType::Invalid:
      break;  // ignored, like the old firmware
  }
}

// Moves every joint from wherever it is to the home pose (all 0 deg), slowly, blocking.
static void goHome(const float start_deg[cfg::NUM_JOINTS]) {
  float servo_start[cfg::NUM_SERVOS];
  const float servo_home[cfg::NUM_SERVOS] = {};
  for (int i = 0; i < cfg::NUM_SERVOS; i++) servo_start[i] = start_deg[i + 1];

  stepper.begin(start_deg[0]);
  servos.begin(servo_start);

  stepper.setSpeed(cfg::STEPPER_BOOT_DEG_PER_S);
  servos.setSpeed(cfg::SERVO_BOOT_DEG_PER_S);
  stepper.setTarget(0.0f);
  servos.setTargets(servo_home);
  setLed(true);
  while (!allAtTarget()) {
    stepper.run();
    servos.update(millis());
  }
  setLed(false);
  stepper.setSpeed(cfg::STEPPER_MAX_DEG_PER_S);
  servos.setSpeed(cfg::SERVO_MAX_DEG_PER_S);
}

void setup() {
#ifdef LED_BUILTIN
  pinMode(LED_BUILTIN, OUTPUT);
#endif
  HOST_SERIAL.begin(cfg::HOST_BAUD);
  sendLine("# dast_1_emb booting");

  if (!encoders.begin()) sendLine("# warning: TCA9548A not responding");

  // Start pose: where the encoders say the joints are, so nothing jumps.
  // Joints without a usable encoder, or all joints while uncalibrated, are assumed at 0 deg.
  float start_deg[cfg::NUM_JOINTS] = {};
  if (cfg::ENCODERS_CALIBRATED) {
    uint16_t raw[cfg::NUM_JOINTS];
    bool ok[cfg::NUM_JOINTS];
    readJointAngles(start_deg, raw, ok);
    for (int j = 0; j < cfg::NUM_JOINTS; j++) {
      if (!ok[j]) {
        char line[48];
        snprintf(line, sizeof(line), "# warning: encoder joint_%d not usable", j + 1);
        sendLine(line);
      }
      start_deg[j] = dast::clampf(start_deg[j], cfg::JOINT_MIN_DEG, cfg::JOINT_MAX_DEG);
    }
  } else {
    sendLine("# encoders not calibrated: assuming the arm is at home");
  }

  goHome(start_deg);
  sendLine("# ready");
}

void loop() {
  // Always pass a fresh millis(): poll() must never see a time older than the last push().
  while (HOST_SERIAL.available() > 0) {
    if (assembler.push(static_cast<char>(HOST_SERIAL.read()), millis())) {
      handleMessage(assembler.message());
      assembler.clear();
    }
  }
  if (assembler.poll(millis())) {
    handleMessage(assembler.message());
    assembler.clear();
  }

  stepper.run();
  servos.update(millis());

  const bool moving = !allAtTarget();
  setLed(moving);
  if (reply_pending && !moving) {
    char line[48];
    if (dast::formatInts('F', last_cmd, cfg::NUM_JOINTS, line, sizeof(line))) sendLine(line);
    reply_pending = false;
  }
}
