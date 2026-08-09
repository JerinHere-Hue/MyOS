#include "IDT.h"

IDTEntry IDT::entries[256];
IDTPointer IDT::pointer;

void IDT::setGate(int n, uint32_t handler, uint16_t selector, uint8_t flags) {
  entries[n].offset_low  = handler & 0xFFFF;
  entries[n].offset_high = (handler >> 16) & 0xFFFF;
  entries[n].selector    = selector;
  entries[n].zero        = 0;
  entries[n].type_attr   = flags;
}

void IDT::install() {
  pointer.limit = sizeof(IDTEntry) * 256 - 1;
  pointer.base  = (uint32_t)&entries;

  asm volatile("lidt %0" : : "m"(pointer));
}
