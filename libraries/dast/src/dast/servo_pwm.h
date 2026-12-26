// Servo pulses from the UNO Q's hardware timers (STM32U585 TIM1, TIM3, TIM4): 50 Hz, 0.4 us steps.
//
// The timer hardware makes every pulse on its own, so interrupts (serial, I2C, ...) cannot change
// the pulse width. The Servo library made them in software from a 4 us timer interrupt; other
// interrupts delayed it by a few us, and the servos twitched.
//
// How it works: analogWrite() lets the Arduino core connect each pin to its timer channel and
// start the timer at the core's 500 Hz. begin() then reprograms those timers' registers to servo
// timing. Never call analogWrite() on a servo pin afterwards: it would undo that.
#pragma once

#include <Arduino.h>

class ServoPwm {
 public:
  static constexpr int MAX_PINS = 8;

  // True if pin has a supported timer channel (D3, D5, D6, D9, D10 on the UNO Q).
  static bool supported(int pin);

  // Starts 50 Hz pulses on pins[0..n-1], pins[i] at start_us[i] from the first pulse. Returns
  // false, and outputs nothing on the timers it could not set up, if a pin is not supported or a
  // timer's clock is not the expected one.
  bool begin(const int pins[], const uint16_t start_us[], int n);

  // Sets the pulse width of an attached pin; it takes effect at the start of the next pulse.
  void write(int pin, uint16_t us);

 private:
  int n_ = 0;
  int pins_[MAX_PINS] = {};
};
