/*
 * timer.hpp
 * - DIV, TIMA, TMA and TAC registers
 * - everything is derived from one 16 bit counter that ticks every t-cycle
 */

#pragma once

#include "mmu_regs.hpp"
#include <cstdint>

// 0xFF04 - DIV: upper byte
// 0xFF05 - TIMA: timer counter
// 0xFF06 - TMA: value TIMA is reloaded with on overflow
// 0xFF07 - TAC: timer control
//    2 - enable
//    1, 0 - clock select
class Timer {
private:
  uint8_t &div_ref;
  uint8_t &tima_ref;
  uint8_t &tma_ref;
  uint8_t &tac_ref;
  IF_REG &interrupt_flag;

  uint16_t counter{0xABCC};
  bool prev_signal{false};

  bool getSignal() const;

public:
  Timer(uint8_t &div, uint8_t &tima, uint8_t &tma, uint8_t &tac,
        IF_REG &if_reg);

  void tick();
  void ResetDIV();
};
