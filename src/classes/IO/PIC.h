#pragma once

class PIC {
  public:
    static void remap();
    static void sendEOI(unsigned char irq);
    static void enableIRQ(unsigned char irq);
    static void disableIRQ(unsigned char irq);
};
