// Host-side tests for libraries/dast/src/dast/core (pure C++). Run: make -C tests
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../libraries/dast/src/dast/core/joint_math.h"
#include "../libraries/dast/src/dast/core/protocol.h"

using namespace dast;

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond)                                                   \
  do {                                                                \
    g_checks++;                                                       \
    if (!(cond)) {                                                    \
      g_failures++;                                                   \
      printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);          \
    }                                                                 \
  } while (0)

#define CHECK_NEAR(a, b, tol) CHECK(fabs((double)(a) - (double)(b)) <= (tol))

// Feeds a string into the assembler; returns true if a message completed on '\n'.
static bool feed(LineAssembler& la, const char* s, uint32_t t) {
  bool done = false;
  for (; *s; s++) done = la.push(*s, t) || done;
  return done;
}

static void test_assembler() {
  LineAssembler la(3);

  // no terminator: completes only after 3 ms of silence
  CHECK(!feed(la, "0,1,2,3,4,5", 100));
  CHECK(!la.poll(101));
  CHECK(!la.poll(102));
  CHECK(la.poll(103));
  CHECK(strcmp(la.message(), "0,1,2,3,4,5") == 0);
  la.clear();
  CHECK(!la.poll(500));  // nothing pending

  // split across reads with a short gap stays one message
  CHECK(!feed(la, "10,-2", 200));
  CHECK(!la.poll(202));
  CHECK(!feed(la, "0,30,0,0,45", 202));
  CHECK(la.poll(205));
  CHECK(strcmp(la.message(), "10,-20,30,0,0,45") == 0);
  la.clear();

  // '\n' (and '\r') terminator completes immediately
  CHECK(feed(la, "E\r\n", 300));
  CHECK(strcmp(la.message(), "E") == 0);
  la.clear();

  // empty line is dropped
  CHECK(!feed(la, "\n", 400));

  // overflow is dropped, then the assembler recovers
  char big[200];
  memset(big, '1', sizeof(big) - 1);
  big[sizeof(big) - 1] = '\0';
  CHECK(!feed(la, big, 500));
  CHECK(!la.poll(510));
  CHECK(feed(la, "1,2,3,4,5,6\n", 600));
  CHECK(strcmp(la.message(), "1,2,3,4,5,6") == 0);
  la.clear();

  // millis() wrap-around
  CHECK(!feed(la, "E", 0xFFFFFFFEu));
  CHECK(!la.poll(0u));
  CHECK(la.poll(1u));
}

static void test_parse() {
  Command c = parseCommand("0,10,-20,30,-40,50", -90, 90);
  CHECK(c.type == CmdType::Move);
  CHECK(c.deg[0] == 0 && c.deg[1] == 10 && c.deg[2] == -20);
  CHECK(c.deg[3] == 30 && c.deg[4] == -40 && c.deg[5] == 50);

  c = parseCommand(" 1 , 2,3,4,5, 6 ", -90, 90);
  CHECK(c.type == CmdType::Move && c.deg[0] == 1 && c.deg[5] == 6);

  // clamping
  c = parseCommand("120,-120,90,-90,0,0", -90, 90);
  CHECK(c.type == CmdType::Move);
  CHECK(c.deg[0] == 90 && c.deg[1] == -90 && c.deg[2] == 90 && c.deg[3] == -90);

  // wrong field count and junk
  CHECK(parseCommand("1,2,3,4,5", -90, 90).type == CmdType::Invalid);
  CHECK(parseCommand("1,2,3,4,5,6,7", -90, 90).type == CmdType::Invalid);
  CHECK(parseCommand("1,2,3,4,5,", -90, 90).type == CmdType::Invalid);
  CHECK(parseCommand("1,2,x,4,5,6", -90, 90).type == CmdType::Invalid);
  CHECK(parseCommand("1;2;3;4;5;6", -90, 90).type == CmdType::Invalid);
  CHECK(parseCommand("1.5,2,3,4,5,6", -90, 90).type == CmdType::Invalid);
  CHECK(parseCommand("", -90, 90).type == CmdType::Invalid);
  CHECK(parseCommand(nullptr, -90, 90).type == CmdType::Invalid);

  // encoder dump
  CHECK(parseCommand("E", -90, 90).type == CmdType::EncoderDump);
  CHECK(parseCommand("e ", -90, 90).type == CmdType::EncoderDump);
  CHECK(parseCommand("Ex", -90, 90).type == CmdType::Invalid);
}

static void test_format() {
  char out[64];
  const int v[6] = {0, -15, 30, 0, 90, -90};
  CHECK(formatInts('F', v, 6, out, sizeof(out)) == strlen("F0,-15,30,0,90,-90"));
  CHECK(strcmp(out, "F0,-15,30,0,90,-90") == 0);
  CHECK(formatInts('F', v, 6, out, 8) == 0);  // too small

  const float f[4] = {0.0f, -12.34f, 179.96f, -0.04f};
  formatTenths('E', f, 4, out, sizeof(out));
  CHECK(strcmp(out, "E0.0,-12.3,180.0,0.0") == 0);
}

static void test_servo_math() {
  const ServoCal s270 = {3, 500, 2500, 270.0f, 1, 0.0f};
  CHECK(degToServoUs(0, s270) == 1500);
  CHECK(degToServoUs(90, s270) == 2167);   // 1500 + 90 * 2000/270
  CHECK(degToServoUs(-90, s270) == 833);
  CHECK(degToServoUs(200, s270) == 2500);  // clamped to travel

  const ServoCal s180 = {9, 500, 2500, 180.0f, 1, 0.0f};
  CHECK(degToServoUs(0, s180) == 1500);
  CHECK(degToServoUs(90, s180) == 2500);
  CHECK(degToServoUs(-90, s180) == 500);

  const ServoCal inv = {9, 500, 2500, 180.0f, -1, 0.0f};
  CHECK(degToServoUs(90, inv) == 500);
  CHECK(degToServoUs(-45, inv) == 2000);

  const ServoCal off = {9, 500, 2500, 180.0f, 1, 9.0f};
  CHECK(degToServoUs(0, off) == 1600);
}

static void test_stepper_math() {
  const float spd = 200.0f * 16.0f / 360.0f;
  CHECK(degToSteps(0, spd) == 0);
  CHECK(degToSteps(90, spd) == 800);
  CHECK(degToSteps(-90, spd) == -800);
  CHECK(degToSteps(1, spd) == 9);
  CHECK_NEAR(stepsToDeg(800, spd), 90.0, 1e-4);
}

static void test_encoder_math() {
  CHECK_NEAR(rawToDeg(1000, 1000, 1), 0.0, 1e-6);
  CHECK_NEAR(rawToDeg(2024, 1000, 1), 90.0, 1e-4);
  CHECK_NEAR(rawToDeg(2024, 1000, -1), -90.0, 1e-4);
  // wrap: zero near the top of the range
  CHECK_NEAR(rawToDeg(100, 4000, 1), 196 * 360.0 / 4096, 1e-4);
  CHECK_NEAR(rawToDeg(4000, 100, 1), -196 * 360.0 / 4096, 1e-4);
  // exactly half a turn maps to -180
  CHECK_NEAR(rawToDeg(2048, 0, 1), -180.0, 1e-4);
}

static void test_step_toward() {
  CHECK_NEAR(stepToward(0, 10, 3), 3, 1e-6);
  CHECK_NEAR(stepToward(9, 10, 3), 10, 1e-6);
  CHECK_NEAR(stepToward(0, -10, 3), -3, 1e-6);
  CHECK_NEAR(stepToward(5, 5, 3), 5, 1e-6);
}

int main() {
  test_assembler();
  test_parse();
  test_format();
  test_servo_math();
  test_stepper_math();
  test_encoder_math();
  test_step_toward();
  printf("%d checks, %d failures\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
