// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#ifndef GAME_STARTUP_POOL_H
#define GAME_STARTUP_POOL_H

#include "DwiContainers.h"

static const char poolLabel[] __attribute__((section(".rodata.pool"), aligned(4))) =
    "source/tl/dwi_memory.h:56";

// A fixed-stride free list. When storage is supplied by the caller, no new
// allocation is required. A previous allocation is released only if owned.
template <class Slot> struct StartupPool {
    Slot *storage;
    Slot *freeList;
    int capacity, used, owned;

    void Init(int count, Slot *buffer) {
        if (owned)
            DWI_free(storage);
        storage = buffer ? buffer : (Slot *)DWI_allocalign(
            poolLabel, sizeof(Slot) * count, 16, 1024);
        freeList = 0;
        capacity = count;
        owned = !buffer;
        used = 0;
        int i = count;
        while (i > 0) {
            --i;
            *reinterpret_cast<Slot **>(storage + i) = freeList;
            freeList = storage + i;
        }
    }
};

#endif
