#include "protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace dast {

// ---------------------------------------------------------------- LineAssembler

void LineAssembler::clear() {
  len_ = 0;
  buf_[0] = '\0';
  last_ms_ = 0;
  overflow_ = false;
}

bool LineAssembler::finish() {
  buf_[len_] = '\0';
  if (overflow_ || len_ == 0) {  // garbage or empty line: drop it
    clear();
    return false;
  }
  return true;
}

bool LineAssembler::push(char c, uint32_t now_ms) {
  last_ms_ = now_ms;
  if (c == '\n') return finish();
  if (c == '\r') return false;
  if (len_ < kCap - 1) {
    buf_[len_++] = c;
  } else {
    overflow_ = true;
  }
  return false;
}

bool LineAssembler::poll(uint32_t now_ms) {
  if (len_ == 0 && !overflow_) return false;
  if (static_cast<uint32_t>(now_ms - last_ms_) < idle_ms_) return false;
  return finish();
}

// ---------------------------------------------------------------- parseCommand

static bool isSpace(char c) { return c == ' ' || c == '\t'; }

Command parseCommand(const char* msg, int min_deg, int max_deg) {
  Command cmd;
  cmd.type = CmdType::Invalid;
  for (int i = 0; i < NUM_JOINTS; i++) cmd.deg[i] = 0;
  if (msg == nullptr) return cmd;

  while (isSpace(*msg)) msg++;
  if ((msg[0] == 'E' || msg[0] == 'e')) {
    const char* rest = msg + 1;
    while (isSpace(*rest)) rest++;
    if (*rest == '\0') cmd.type = CmdType::EncoderDump;
    return cmd;
  }

  const char* p = msg;
  for (int i = 0; i < NUM_JOINTS; i++) {
    while (isSpace(*p)) p++;
    char* end = nullptr;
    const long v = strtol(p, &end, 10);
    if (end == p) return cmd;  // no number
    p = end;
    while (isSpace(*p)) p++;
    const bool last = (i == NUM_JOINTS - 1);
    if (last ? (*p != '\0') : (*p != ',')) return cmd;  // wrong separator or field count
    if (!last) p++;
    long c = v < min_deg ? min_deg : v;
    c = c > max_deg ? max_deg : c;
    cmd.deg[i] = static_cast<int>(c);
  }
  cmd.type = CmdType::Move;
  return cmd;
}

// ---------------------------------------------------------------- formatting

size_t formatInts(char prefix, const int* vals, int n, char* out, size_t out_size) {
  size_t len = 0;
  int w = snprintf(out, out_size, "%c", prefix);
  if (w < 0 || static_cast<size_t>(w) >= out_size) return 0;
  len = w;
  for (int i = 0; i < n; i++) {
    w = snprintf(out + len, out_size - len, i == 0 ? "%d" : ",%d", vals[i]);
    if (w < 0 || len + w >= out_size) return 0;
    len += w;
  }
  return len;
}

size_t formatTenths(char prefix, const float* vals, int n, char* out, size_t out_size) {
  size_t len = 0;
  int w = snprintf(out, out_size, "%c", prefix);
  if (w < 0 || static_cast<size_t>(w) >= out_size) return 0;
  len = w;
  for (int i = 0; i < n; i++) {
    const float v = vals[i];
    const long tenths = v >= 0.0f ? static_cast<long>(v * 10.0f + 0.5f)
                                  : -static_cast<long>(-v * 10.0f + 0.5f);
    const long a = tenths < 0 ? -tenths : tenths;
    w = snprintf(out + len, out_size - len, "%s%s%ld.%ld", i == 0 ? "" : ",",
                 tenths < 0 ? "-" : "", a / 10, a % 10);
    if (w < 0 || len + w >= out_size) return 0;
    len += w;
  }
  return len;
}

}  // namespace dast
