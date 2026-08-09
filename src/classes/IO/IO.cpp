#include "IO.h"
#include "Ports.h"

int IO::cursor = 0;

void IO::updateCursor() {
  unsigned short pos = (unsigned short)cursor;

  // VGA CRT controller: index register (0x3D4) selects which register to
  // write, then the actual value goes to the data register (0x3D5)
  Ports::outb(0x3D4, 0x0F);
  Ports::outb(0x3D5, (unsigned char)(pos & 0xFF));
  Ports::outb(0x3D4, 0x0E);
  Ports::outb(0x3D5, (unsigned char)((pos >> 8) & 0xFF));
}

void IO::putChar(char c) {
  char* video = (char*)0xB8000;

  if (c == '\n') {
    // move cursor to the start of the next row (80 columns per row)
    cursor = (cursor / 80 + 1) * 80;
    updateCursor();
    return;
  }

  video[cursor * 2] = c;
  video[cursor * 2 + 1] = 0x0F;

  cursor++;
  updateCursor();
}

void IO::backspace() {
  if (cursor > 0) {
    cursor--;

    char* video = (char*)0xB8000;
    video[cursor * 2] = ' ';
    video[cursor * 2 + 1] = 0x0F;

    updateCursor();
  }
}

void IO::print(const char* text) {
  while (*text) {
    putChar(*text);
    text++;
  }
}

void IO::println(const char* text) {
  print(text);
  putChar('\n');
}

void IO::printColor(const char* text, Color fg, Color bg) {
  char* video = (char*)0xB8000;

  // attribute byte: high nibble = background, low nibble = foreground
  char attribute = (bg << 4) | (fg & 0x0F);

  while (*text) {
    if (*text == '\n') {
      cursor = (cursor / 80 + 1) * 80;
      text++;
      continue;
    }

    video[cursor * 2] = *text;
    video[cursor * 2 + 1] = attribute;

    cursor++;
    text++;
  }

  updateCursor();
}

void IO::clearScreen() {
  char* video = (char*)0xB8000;

  for (int i = 0; i < 80 * 25; i++) {
    video[i * 2] = ' ';
    video[i * 2 + 1] = 0x0F;
  }
  cursor = 0;
  updateCursor();
}

ColorText IO::col(const char* text, Color fg, Color bg) {
  return ColorText{text, fg, bg};
}

IO& IO::operator<<(const ColorText& ct) {
  printColor(ct.text, ct.fg, ct.bg);
  return *this;
}

IO out;
