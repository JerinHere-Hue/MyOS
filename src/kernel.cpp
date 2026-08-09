#include "classes/IO/IO.h"
#include "classes/IDT/IDT.h"
#include "classes/IO/PIC.h"
#include "classes/IO/Keyboard.h"
#include "classes/IO/Shell.h"
#include "classes/Memory/Memory.h"

void BootLogs();
void InitInterrupts();
void Boot();

extern "C" void main() {
  Boot();

  while (1) {
    // the CPU sits here doing nothing until a real interrupt fires
  }
}

void BootLogs() {
  IO::clearScreen();
  out << IO::col("Kernel [", WHITE) << IO::col("Ok", GREEN) << IO::col("]\n", WHITE);
  out << IO::col("CPU [", WHITE) << IO::col("ONLINE", GREEN) << IO::col("]\n", WHITE);
  out << IO::col("Memory [", WHITE) << IO::col("Ready", GREEN) << IO::col("]\n", WHITE);
  out << IO::col("Keyboard [", WHITE) << IO::col("StandBy", GREEN) << IO::col("]\n", WHITE);
}

void InitInterrupts() {
  // 0x08 = the code segment selector from your GDT (offset of GDT_Code)
  // 0x8E = present, ring 0, 32-bit interrupt gate
  IDT::setGate(33, (uint32_t)keyboardHandler, 0x08, 0x8E);

  IDT::install();
  PIC::remap();

  asm volatile("sti"); // "set interrupt flag" - CPU now accepts hardware interrupts
}

void Boot() {
  BootLogs();
  InitInterrupts();
  Memory::init();
  Shell::showPrompt();
}
