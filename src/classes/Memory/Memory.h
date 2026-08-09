#pragma once
#include <stdint.h>
#include <stddef.h>

// Fixed, known-safe placeholder heap location for now.
// 1MB mark is conventionally free RAM on a PC. This will be replaced
// once we parse a real memory map (int 0x15, ah=0xE820) later on.
#define HEAP_START 0x100000
#define HEAP_SIZE  (1024 * 1024) // 1MB heap

class Memory {
  public:
    static void init();
    static void* malloc(size_t size);
    static void free(void* ptr);

  private:
    struct BlockHeader {
      size_t size;
      bool used;
      BlockHeader* next;
    };

    static BlockHeader* freeList;
};
