#pragma once
#include <stdint.h>

struct IDTEntry {
  uint16_t offset_low;
  uint16_t selector;
  uint8_t  zero;
  uint8_t  type_attr;
  uint16_t offset_high;
} __attribute__((packed));

struct IDTPointer {
  uint16_t limit;
  uint32_t base;
} __attribute__((packed));

class IDT {
  public:
    static void setGate(int n, uint32_t handler, uint16_t selector, uint8_t flags);
    static void install();
  private:
    static IDTEntry entries[256];
    static IDTPointer pointer;
};
