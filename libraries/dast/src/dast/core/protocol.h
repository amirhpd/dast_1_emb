// Serial protocol with the ROS host (dast_1 hw_interface). Pure C++, unit-tested in tests/.
//
// Host -> MCU:  "j1,j2,j3,j4,j5,j6"  six integer degrees, NO terminator (a trailing '\n' is
//               also accepted). A message ends at '\n' or after a short silence on the line.
//               "E"                  debug: dump encoder angles.
// MCU -> host:  "F<j1>,...,<j6>\r\n"  sent once the commanded move is finished.
//               Other lines (starting with '#', 'E', 'R') are ignored by the host.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace dast {

constexpr int NUM_JOINTS = 6;

// Collects bytes into one message.
class LineAssembler {
 public:
  explicit LineAssembler(uint32_t idle_ms) : idle_ms_(idle_ms) { clear(); }

  // Adds one byte received at now_ms. Returns true when a message is complete ('\n' seen).
  bool push(char c, uint32_t now_ms);

  // Call when no byte is waiting. Returns true when a message is complete because the line
  // has been silent for idle_ms.
  bool poll(uint32_t now_ms);

  // The completed message (valid after push/poll returned true, until clear()).
  const char* message() const { return buf_; }

  void clear();

 private:
  static constexpr size_t kCap = 64;
  char buf_[kCap];
  size_t len_;
  uint32_t last_ms_;
  bool overflow_;
  uint32_t idle_ms_;

  bool finish();
};

enum class CmdType { Invalid, Move, EncoderDump };

struct Command {
  CmdType type;
  int deg[NUM_JOINTS];  // valid for Move, already clamped to [min_deg, max_deg]
};

Command parseCommand(const char* msg, int min_deg, int max_deg);

// Writes "<prefix>v0,v1,...,vn-1" into out. Returns the length, or 0 if out is too small.
size_t formatInts(char prefix, const int* vals, int n, char* out, size_t out_size);

// Same, with each value rounded to one decimal ("-12.3"). No printf float support needed.
size_t formatTenths(char prefix, const float* vals, int n, char* out, size_t out_size);

}  // namespace dast
