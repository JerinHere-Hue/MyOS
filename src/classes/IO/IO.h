#pragma once

enum Color {
  BLACK = 0,
  BLUE = 1,
  GREEN = 2,
  CYAN = 3,
  RED = 4,
  MAGENTA = 5,
  BROWN = 6,
  LIGHT_GREY = 7,
  DARK_GREY = 8,
  LIGHT_BLUE = 9,
  LIGHT_GREEN = 10,
  LIGHT_CYAN = 11,
  LIGHT_RED = 12,
  LIGHT_MAGENTA = 13,
  YELLOW = 14,
  WHITE = 15
};

struct ColorText {
  const char* text;
  Color fg;
  Color bg;
};

class IO {
  public:
    static void putChar(char c);
    static void print(const char* text);
    static void println(const char* text);
    static void printColor(const char* text, Color fg, Color bg = BLACK);
    static void clearScreen();
    static void backspace();

    static ColorText col(const char* text, Color fg, Color bg = BLACK);

    IO& operator<<(const ColorText& ct);
  private:
    static int cursor;
    static void updateCursor();
};

extern IO out;
