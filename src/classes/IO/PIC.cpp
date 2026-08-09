#include "PIC.h"
#include "Ports.h"

#define PIC1        0x20
#define PIC2        0xA0
#define PIC1_DATA   0x21
#define PIC2_DATA   0xA1

void PIC::remap() {
  // tell both PICs we're about to reconfigure them
  Ports::outb(PIC1, 0x11);
  Ports::outb(PIC2, 0x11);

  // give each PIC a new starting interrupt number, clear of the CPU's
  // reserved 0-31 range
  Ports::outb(PIC1_DATA, 0x20); // master PIC now starts at interrupt 32
  Ports::outb(PIC2_DATA, 0x28); // slave PIC now starts at interrupt 40

  // tell the master/slave PICs how they're wired to each other
  Ports::outb(PIC1_DATA, 0x04);
  Ports::outb(PIC2_DATA, 0x02);

  // set both to standard 8086 mode
  Ports::outb(PIC1_DATA, 0x01);
  Ports::outb(PIC2_DATA, 0x01);

  // mask everything except IRQ1 (keyboard) — every other IRQ has no
  // handler installed yet, and an unhandled interrupt will crash the CPU
  Ports::outb(PIC1_DATA, 0xFD); // 11111101 - only bit 1 (IRQ1) is unmasked
  Ports::outb(PIC2_DATA, 0xFF); // mask everything on the slave PIC
}

void PIC::sendEOI(unsigned char irq) {
  if (irq >= 8) {
    Ports::outb(PIC2, 0x20);
  }
  Ports::outb(PIC1, 0x20);
}

void PIC::enableIRQ(unsigned char irq) {
  uint16_t port;

  if (irq < 8) {
    port = PIC1_DATA;
  } else {
    port = PIC2_DATA;
    irq -= 8;
  }

  uint8_t mask = Ports::inb(port);   // read the current mask
  mask &= ~(1 << irq);               // clear just this one bit (0 = allowed)
  Ports::outb(port, mask);           // write the updated mask back
}

void PIC::disableIRQ(unsigned char irq) {
  uint16_t port;

  if (irq < 8) {
    port = PIC1_DATA;
  } else {
    port = PIC2_DATA;
    irq -= 8;
  }

  uint8_t mask = Ports::inb(port);   // read the current mask
  mask |= (1 << irq);                // set just this one bit (1 = blocked)
  Ports::outb(port, mask);           // write the updated mask back
}
