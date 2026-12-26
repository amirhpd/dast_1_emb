#include "servo_pwm.h"

#include <stm32u5xx_ll_tim.h>

namespace {

struct PwmPin {
  int pin;
  TIM_TypeDef* tim;
  uint32_t channel;
};

// UNO Q pin -> timer channel (core variant overlay arduino_uno_q_stm32u585xx.overlay, "pwms").
// TIM3 and TIM4 each drive two servos: they share the period, each channel has its own pulse.
// D3 = PB0 TIM3_CH3, D5 = PA11 TIM1_CH4, D6 = PB1 TIM3_CH4, D9 = PB8 TIM4_CH3, D10 = PB9 TIM4_CH4.
const PwmPin PWM_PINS[] = {
    {3, TIM3, LL_TIM_CHANNEL_CH3},
    {5, TIM1, LL_TIM_CHANNEL_CH4},
    {6, TIM3, LL_TIM_CHANNEL_CH4},
    {9, TIM4, LL_TIM_CHANNEL_CH3},
    {10, TIM4, LL_TIM_CHANNEL_CH4},
};

// The core starts every PWM pin at 500 Hz (PWM_HZ(500) in the variant overlay). From the period it
// programmed, (ARR + 1) * (PSC + 1) * 500 is the timer's input clock.
constexpr uint32_t CORE_PWM_HZ = 500;
// Timer input clock expected from the core's board file: 160 MHz system clock, APB prescalers 1.
constexpr uint32_t TIMER_CLOCK_HZ = 160000000;
constexpr uint32_t TICK_HZ = 2500000;                 // 0.4 us per timer count
constexpr uint32_t SERVO_PERIOD_TICKS = TICK_HZ / 50;  // 20 ms = 50 Hz, 50000 counts (16-bit ok)

const PwmPin* find(int pin) {
  for (const PwmPin& p : PWM_PINS) {
    if (p.pin == pin) return &p;
  }
  return nullptr;
}

uint32_t usToTicks(uint16_t us) { return static_cast<uint32_t>(us) * (TICK_HZ / 500000) / 2; }

void setCompare(const PwmPin& p, uint32_t ticks) {
  switch (p.channel) {
    case LL_TIM_CHANNEL_CH1: LL_TIM_OC_SetCompareCH1(p.tim, ticks); break;
    case LL_TIM_CHANNEL_CH2: LL_TIM_OC_SetCompareCH2(p.tim, ticks); break;
    case LL_TIM_CHANNEL_CH3: LL_TIM_OC_SetCompareCH3(p.tim, ticks); break;
    case LL_TIM_CHANNEL_CH4: LL_TIM_OC_SetCompareCH4(p.tim, ticks); break;
  }
}

}  // namespace

bool ServoPwm::supported(int pin) { return find(pin) != nullptr; }

bool ServoPwm::begin(const int pins[], const uint16_t start_us[], int n) {
  n_ = 0;
  if (n > MAX_PINS) return false;
  for (int i = 0; i < n; i++) {
    if (!find(pins[i])) return false;
  }

  // 1. Let the core connect each pin to its timer channel and start the timer (500 Hz, tiny duty).
  for (int i = 0; i < n; i++) analogWrite(pins[i], 1);

  // 2. Check each timer's clock, then switch it to servo timing. The new values are loaded
  //    together at the update event in step 4, so no odd-length pulse is sent.
  TIM_TypeDef* timers[MAX_PINS] = {};
  int n_timers = 0;
  bool ok = true;
  for (int i = 0; i < n; i++) {
    TIM_TypeDef* tim = find(pins[i])->tim;
    bool seen = false;
    for (int t = 0; t < n_timers; t++) seen = seen || timers[t] == tim;
    if (seen) continue;
    timers[n_timers++] = tim;

    const uint64_t clock = static_cast<uint64_t>(LL_TIM_GetAutoReload(tim) + 1) *
                           (LL_TIM_GetPrescaler(tim) + 1) * CORE_PWM_HZ;
    if (clock != TIMER_CLOCK_HZ) {
      ok = false;
      continue;
    }
    LL_TIM_SetPrescaler(tim, TIMER_CLOCK_HZ / TICK_HZ - 1);
    LL_TIM_SetAutoReload(tim, SERVO_PERIOD_TICKS - 1);
    LL_TIM_EnableARRPreload(tim);
  }
  if (!ok) {
    // Unexpected clock: stop the pulses rather than send wrong ones (a servo without pulses is limp).
    for (int i = 0; i < n; i++) setCompare(*find(pins[i]), 0);
    return false;
  }

  // 3. Start pulse widths, buffered (preload) so later writes only change whole pulses.
  for (int i = 0; i < n; i++) {
    const PwmPin& p = *find(pins[i]);
    LL_TIM_OC_EnablePreload(p.tim, p.channel);
    setCompare(p, usToTicks(start_us[i]));
    pins_[n_++] = pins[i];
  }

  // 4. Load prescaler, period and pulse widths now, and restart each timer's count.
  for (int t = 0; t < n_timers; t++) LL_TIM_GenerateEvent_UPDATE(timers[t]);
  return true;
}

void ServoPwm::write(int pin, uint16_t us) {
  for (int i = 0; i < n_; i++) {
    if (pins_[i] == pin) {
      setCompare(*find(pin), usToTicks(us));
      return;
    }
  }
}
