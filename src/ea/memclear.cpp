// MEM_clear: zero a block of memory.
#include "EACore.h"

void MEM_clear(void* address, int size) {
    MEM_fill(address, 0, size);
}
