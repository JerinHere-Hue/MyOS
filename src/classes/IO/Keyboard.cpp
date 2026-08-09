#include "Keyboard.h"
#include "Ports.h"
#include "PIC.h"
#include "IO.h"
#include "Shell.h"

static const char scancodeTable[128] = {
  0,   27,  '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
  '\t','q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
  0,   'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'','`',
  0,   '\\','z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
  '*', 0,   ' ', 0
};

extern "C" __attribute__((interrupt)) void keyboardHandler(InterruptFrame* frame) {
  unsigned char scancode = Ports::inb(0x60);

  // high bit set = key release, ignore those for now
  if (!(scancode & 0x80)) {
    char c = scancodeTable[scancode];
    if (c) {
      Shell::onChar(c);
    }
  }

  PIC::sendEOI(1); // IRQ1 = keyboard
}

void Keyboard::start() {
  PIC::enableIRQ(1); // IRQ1 = keyboard
}

void Keyboard::stop() {
  PIC::disableIRQ(1); // IRQ1 = keyboard
}
