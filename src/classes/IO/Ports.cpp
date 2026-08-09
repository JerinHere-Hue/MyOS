#include "Ports.h"

uint8_t Ports::inb(uint16_t port) {
  uint8_t result;
  asm volatile("inb %1, %0" : "=a"(result) : "Nd"(port));
  return result;
}

void Ports::outb(uint16_t port, uint8_t value) {
  asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

uint16_t Ports::inw(uint16_t port) {
  uint16_t result;
  asm volatile("inw %1, %0" : "=a"(result) : "Nd"(port));
  return result;
}

void Ports::outw(uint16_t port, uint16_t value) {
  asm volatile("outw %0, %1" : : "a"(value), "Nd"(port));
}
