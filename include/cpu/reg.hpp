/*
 * Registers
 * - make use of struct/union for ease of access
 * - take care of endianness
 * - interface for working with flag register
 */

#ifndef REG_H
#define REG_H

#include <cstdint>

class Registers {
private:
  // delete copy and assignment constructors
  Registers(const Registers &) = delete;
  Registers operator=(const Registers &) = delete;

public:
  Registers();

// ISO C++ doesn't allow anonymous structs which is so stupid
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
  struct {
    union {
      struct {
        struct {
          uint8_t ignore : 4;
          uint8_t c : 1;
          uint8_t h : 1;
          uint8_t n : 1;
          uint8_t z : 1;
        } f;
        uint8_t a;
      };
      uint16_t af;
    };
  };
  struct {
    union {
      struct {
        uint8_t c;
        uint8_t b;
      };
      uint16_t bc;
    };
  };
  struct {
    union {
      struct {
        uint8_t e;
        uint8_t d;
      };
      uint16_t de;
    };
  };
  struct {
    union {
      struct {
        uint8_t l;
        uint8_t h;
      };
      uint16_t hl;
    };
  };
#pragma GCC diagnostic pop

  uint16_t sp{0};
  uint16_t pc{0};
  bool ime{false};
  bool ime_scheduled{false}; // EI enables ime one instruction late
  bool halted{false};        // sleeping until an interrupt is pending
  bool stopped = false;

  // HACK: for setting and getting f directly
  void set_f(uint8_t);
  uint8_t get_f() const;

  void set_z(uint8_t val);

  // WARN: ONLY FOR INCREMENT BY ONE
  void set_h(uint8_t val);

  // overload for two number addition
  void set_h(uint8_t a, uint8_t b);
  void set_c(uint8_t a, uint8_t b);
};

#endif
