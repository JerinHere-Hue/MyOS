#pragma once
#include <stdint.h>

class Ports {
  public:
    static uint8_t inb(uint16_t port);
    static uint16_t inw(uint16_t port);
    static void outb(uint16_t port, uint8_t value);
    static void outw(uint16_t port, uint16_t value);
};
