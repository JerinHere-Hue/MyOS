#include "Disk.h"
#include "../IO/Ports.h"

// Primary ATA bus, standard PC-compatible port layout
#define ATA_DATA       0x1F0
#define ATA_SECCOUNT   0x1F2
#define ATA_LBA_LOW    0x1F3
#define ATA_LBA_MID    0x1F4
#define ATA_LBA_HIGH   0x1F5
#define ATA_DRIVE_HEAD 0x1F6
#define ATA_COMMAND    0x1F7
#define ATA_STATUS     0x1F7

#define CMD_READ  0x20
#define CMD_WRITE 0x30
#define CMD_FLUSH 0xE7

static void settle() {
  // the drive needs ~400ns to settle after being selected before its
  // status register is trustworthy — 4 dummy reads (~100ns each) covers this
  for (int i = 0; i < 4; i++) {
    Ports::inb(ATA_STATUS);
  }
}

// For commands that actually transfer data (READ/WRITE): wait until the
// drive raises DRQ, meaning it's ready to send/receive the 256 data words.
void Disk::waitDRQ() {
  settle();
  while (true) {
    uint8_t status = Ports::inb(ATA_STATUS);
    if (status & 0x01) {
      return; // error bit set — caller has no way to see this yet
    }
    if (status & 0x08) {
      return; // DRQ set, ready for data transfer
    }
  }
}

// For commands with no data phase at all (like FLUSH CACHE): DRQ will
// NEVER be set for these, so just wait for the busy bit to clear instead.
void Disk::waitBSY() {
  settle();
  while (true) {
    uint8_t status = Ports::inb(ATA_STATUS);
    if (status & 0x01) {
      return; // error
    }
    if (!(status & 0x80)) {
      return; // BSY (bit 7) cleared, command finished
    }
  }
}

void Disk::readSector(uint32_t lba, uint8_t* buffer) {
  Ports::outb(ATA_DRIVE_HEAD, 0xE0 | ((lba >> 24) & 0x0F));
  Ports::outb(ATA_SECCOUNT, 1);
  Ports::outb(ATA_LBA_LOW,  (uint8_t)(lba));
  Ports::outb(ATA_LBA_MID,  (uint8_t)(lba >> 8));
  Ports::outb(ATA_LBA_HIGH, (uint8_t)(lba >> 16));
  Ports::outb(ATA_COMMAND, CMD_READ);

  waitDRQ();

  for (int i = 0; i < 256; i++) {
    uint16_t data = Ports::inw(ATA_DATA);
    buffer[i * 2]     = (uint8_t)(data);
    buffer[i * 2 + 1] = (uint8_t)(data >> 8);
  }
}

void Disk::writeSector(uint32_t lba, uint8_t* buffer) {
  Ports::outb(ATA_DRIVE_HEAD, 0xE0 | ((lba >> 24) & 0x0F));
  Ports::outb(ATA_SECCOUNT, 1);
  Ports::outb(ATA_LBA_LOW,  (uint8_t)(lba));
  Ports::outb(ATA_LBA_MID,  (uint8_t)(lba >> 8));
  Ports::outb(ATA_LBA_HIGH, (uint8_t)(lba >> 16));
  Ports::outb(ATA_COMMAND, CMD_WRITE);

  waitDRQ();

  for (int i = 0; i < 256; i++) {
    uint16_t data = buffer[i * 2] | (buffer[i * 2 + 1] << 8);
    Ports::outw(ATA_DATA, data);
  }

  waitBSY(); // wait for the write itself to finish before flushing

  Ports::outb(ATA_COMMAND, CMD_FLUSH); // force the write out of the drive's cache
  waitBSY(); // flush has no data phase — DRQ will never set, wait for BSY instead
}
