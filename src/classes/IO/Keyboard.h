#pragma once

struct InterruptFrame;

extern "C" __attribute__((interrupt)) void keyboardHandler(InterruptFrame* frame);

class Keyboard {
  public:
    static void start();
    static void stop();
};
