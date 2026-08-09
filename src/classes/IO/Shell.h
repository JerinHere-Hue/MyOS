#pragma once

class Shell {
  public:
    static void onChar(char c);
    static void showPrompt();
  private:
    static char buffer[256];
    static int length;
    static void runCommand();
};
