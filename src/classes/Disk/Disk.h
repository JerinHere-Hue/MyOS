#pragma once
#include <stdint.h>

class Disk {
  public:
    static void readSector(uint32_t lba, uint8_t* buffer);
    static void writeSector(uint32_t lba, uint8_t* buffer);
  private:
    static void waitDRQ();
    static void waitBSY();
};
