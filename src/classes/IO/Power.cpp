#include "Power.h"
#include "Ports.h"
#include "Keyboard.h"

void Power::shutdown() {
  Keyboard::stop();
  // QEMU-specific: writing 0x2000 to port 0x604 is recognized by QEMU's
  // emulated ACPI power management as a shutdown request. This is a QEMU
  // convenience trick, not a real hardware standard — it won't work on
  // real hardware or VirtualBox. A proper shutdown requires parsing the
  // machine's real ACPI tables, which is a much bigger topic for later.
  Ports::outw(0x604, 0x2000);
}
