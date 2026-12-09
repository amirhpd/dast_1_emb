#include "encoders.h"

#include <Wire.h>

#include "config.h"

namespace {
constexpr uint8_t AS5600_ADDR = 0x36;
constexpr uint8_t REG_STATUS = 0x0B;     // bit5 MD: magnet detected, bit4 ML: too weak, bit3 MH: too strong
constexpr uint8_t REG_RAW_ANGLE = 0x0C;  // 0x0C (high 4 bits), 0x0D (low 8 bits)
}  // namespace

bool Encoders::begin() {
  if (cfg::TCA_RESET_PIN >= 0) {
    pinMode(cfg::TCA_RESET_PIN, OUTPUT);
    digitalWrite(cfg::TCA_RESET_PIN, LOW);
    delay(1);
    digitalWrite(cfg::TCA_RESET_PIN, HIGH);
    delay(1);
  }
  Wire.begin();
  Wire.setClock(cfg::I2C_CLOCK_HZ);
  Wire.beginTransmission(cfg::TCA_ADDR);
  return Wire.endTransmission() == 0;
}

bool Encoders::select(uint8_t ch) {
  if (ch > 7) return false;
  Wire.beginTransmission(cfg::TCA_ADDR);
  Wire.write(static_cast<uint8_t>(1u << ch));
  return Wire.endTransmission() == 0;
}

bool Encoders::readRegs(uint8_t reg, uint8_t* data, uint8_t len) {
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;  // repeated start
  if (Wire.requestFrom(AS5600_ADDR, len) != len) return false;
  for (uint8_t i = 0; i < len; i++) data[i] = Wire.read();
  return true;
}

bool Encoders::readRaw(uint8_t ch, uint16_t& raw) {
  uint8_t d[2];
  if (!select(ch) || !readRegs(REG_RAW_ANGLE, d, 2)) return false;
  raw = (static_cast<uint16_t>(d[0] & 0x0F) << 8) | d[1];
  return true;
}

bool Encoders::magnetOk(uint8_t ch) {
  uint8_t status;
  if (!select(ch) || !readRegs(REG_STATUS, &status, 1)) return false;
  const bool detected = status & 0x20;
  const bool too_weak = status & 0x10;
  const bool too_strong = status & 0x08;
  return detected && !too_weak && !too_strong;
}
