// MEM_initadr makes the first memory class, in the given block.
#include "MemClass.h"

extern "C" int MEM_initadr(void* address, int size) {
    return MEMCLASS_create(0, "RAM", address, size, 32, 32, 0, false, false, true);
}
