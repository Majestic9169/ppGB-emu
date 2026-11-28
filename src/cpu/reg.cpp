/*
 * Registers
 * - make use of struct/union for ease of access
 * - take care of endianness
 * - interface for working with flag register
 */

#include "../../include/cpu/reg.hpp"
#include <cstdint>

Registers::Registers() {
  // initialise registers to value after bootrom
  // af = 0x01b0;
  // bc = 0x0013;
  // de = 0x00d8;
  // hl = 0x014d;
  // sp = 0xfffe;
  // pc = 0x0100;
}

void Registers::set_f(uint8_t flag) {
  f.ignore = flag & 0x0f;
  f.z = (flag & 0x80) >> 7;
  f.n = (flag & 0x40) >> 6;
  f.h = (flag & 0x20) >> 5;
  f.c = (flag & 0x10) >> 4;
}

uint8_t Registers::get_f() const { return af & 0x00FF; }

void Registers::set_z(uint8_t val) {
  if (val == 0) {
    f.z = 1;
  } else {
    f.z = 0;
  }
}

// WARN: ONLY FOR INCREMENT BY ONE
// don't overuse this
void Registers::set_h(uint8_t val) {
  if ((val & 0x0f) == 0x0f) {
    f.h = 1;
  } else {
    f.h = 0;
  }
}

// overload for two number addition
void Registers::set_h(uint8_t a, uint8_t b) {
  uint8_t res = (a & 0x0f) + (b & 0x0f);
  if ((res & 0xf0)) {
    f.h = 1;
  } else {
    f.h = 0;
  }
}

void Registers::set_c(uint8_t a, uint8_t b) {
  uint16_t res = a + b;
  if ((res & 0xff00)) {
    f.c = 1;
  } else {
    f.c = 0;
  }
}
