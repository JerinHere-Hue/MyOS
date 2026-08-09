#include "Shell.h"
#include "IO.h"
#include "Power.h"

char Shell::buffer[256];
int Shell::length = 0;

// no standard library here, so we write our own tiny string comparison
static bool strEquals(const char* a, const char* b) {
  while (*a && *b) {
    if (*a != *b) {
      return false;
    }
    a++;
    b++;
  }
  return *a == *b; // both must have hit their null terminator together
}

void Shell::showPrompt() {
  IO::print("> ");
}

void Shell::onChar(char c) {
  if (c == '\n') {
    IO::putChar('\n');
    buffer[length] = 0; // null-terminate the finished line
    runCommand();
    length = 0;
    showPrompt();
    return;
  }

  if (c == '\b') {
    if (length > 0) {
      length--;
      IO::backspace();
    }
    return;
  }

  if (length < 255) {
    buffer[length] = c;
    length++;
    IO::putChar(c);
  }
}

void Shell::runCommand() {
  if (length == 0) {
    return; // empty line, nothing to do
  }

  if (strEquals(buffer, "help")) {
    IO::println("Available commands: help, clear, shutdown");
  } else if (strEquals(buffer, "clear")) {
    IO::clearScreen();
  } else if (strEquals(buffer, "shutdown")) {
    IO::println("Shutting down...");
    Power::shutdown();
  } else {
    IO::print("Unknown command: ");
    IO::println(buffer);
  }
}
