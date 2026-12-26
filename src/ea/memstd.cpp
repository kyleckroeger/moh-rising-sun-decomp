// An allocation's size and name (memstd.cpp).
#include "MemClass.h"

extern "C" int MEM_size(void* address) {
    return ((MEMBLOCK*)((char*)address - 16))->size;
}

// The GR8E69 free hook passes this result as the optional allocation name.
extern "C" const char* MEM_name(void*) {
    return 0;
}
