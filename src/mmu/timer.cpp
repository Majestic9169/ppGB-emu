/*
 * timer.cpp
 * - DIV, TIMA, TMA and TAC registers
 */

#include "../../include/mmu/timer.hpp"
#include <cstdint>

Timer::Timer(uint8_t &div, uint8_t &tima, uint8_t &tma, uint8_t &tac,
             IF_REG &if_reg)
    : div_ref{div}, tima_ref{tima}, tma_ref{tma}, tac_ref{tac},
      interrupt_flag{if_reg} {}

bool Timer::getSignal() const {
  static constexpr int COUNTER_BITS[]{9, 3, 5, 7};
  return (tac_ref & 0x04) && ((counter >> COUNTER_BITS[tac_ref & 0x03]) & 1);
}

void Timer::tick() {
  counter++;
  div_ref = counter >> 8;

  bool signal = getSignal();
  if (prev_signal && !signal && ++tima_ref == 0) {
    tima_ref = tma_ref;
    interrupt_flag.ReqTimer();
  }
  prev_signal = signal;
}

void Timer::ResetDIV() {
  counter = 0;
  div_ref = 0;
}
