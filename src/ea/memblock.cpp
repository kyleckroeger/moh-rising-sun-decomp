// MEM_initblock writes a block header and returns the block's total length. The name and tail size are not stored.
#include "MemClass.h"

int MEM_initblock(MEMBLOCK* block, const char* name, int size, int tailsize, int flags, MEMBLOCK* prev,
                  MEMBLOCK* next) {
    block->magic = 0x424d;
    block->flags = flags;
    block->size = size;
    block->next = next;
    block->prev = prev;
    return (char*)block + size + 16 - (char*)block;
}
