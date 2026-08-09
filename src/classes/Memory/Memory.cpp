#include "Memory.h"

Memory::BlockHeader* Memory::freeList = nullptr;

void Memory::init() {
  freeList = (BlockHeader*)HEAP_START;
  freeList->size = HEAP_SIZE - sizeof(BlockHeader);
  freeList->used = false;
  freeList->next = nullptr;
}

void* Memory::malloc(size_t size) {
  BlockHeader* current = freeList;

  while (current) {
    if (!current->used && current->size >= size) {

      // if this block is big enough to hold the request AND leave room
      // for another usable block afterward, split it into two
      if (current->size > size + sizeof(BlockHeader)) {
        BlockHeader* newBlock = (BlockHeader*)((uint8_t*)current + sizeof(BlockHeader) + size);
        newBlock->size = current->size - size - sizeof(BlockHeader);
        newBlock->used = false;
        newBlock->next = current->next;

        current->size = size;
        current->next = newBlock;
      }

      current->used = true;
      return (void*)((uint8_t*)current + sizeof(BlockHeader));
    }

    current = current->next;
  }

  return nullptr; // no block big enough was found
}

void Memory::free(void* ptr) {
  if (!ptr) {
    return;
  }

  BlockHeader* block = (BlockHeader*)((uint8_t*)ptr - sizeof(BlockHeader));
  block->used = false;

  // basic coalescing: if the very next block is also free, merge them
  // into one bigger free block instead of leaving two small fragments
  if (block->next && !block->next->used) {
    block->size += sizeof(BlockHeader) + block->next->size;
    block->next = block->next->next;
  }
}
