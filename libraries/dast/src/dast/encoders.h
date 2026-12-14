// AS5600 magnetic encoders behind a TCA9548A I2C multiplexer.
// All AS5600 share address 0x36, so the mux selects one channel (= one joint) at a time.
#pragma once

#include <Arduino.h>

class Encoders {
 public:
  // Starts Wire and resets the mux. Returns true if the mux answers.
  bool begin();

  // Reads the 12-bit RAW ANGLE (0..4095) of the encoder on mux channel ch.
  bool readRaw(uint8_t ch, uint16_t& raw);

  // True if the AS5600 on channel ch sees a magnet of usable strength.
  bool magnetOk(uint8_t ch);

 private:
  bool select(uint8_t ch);
  bool readRegs(uint8_t reg, uint8_t* data, uint8_t len);
};
