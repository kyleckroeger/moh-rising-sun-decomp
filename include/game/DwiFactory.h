// AI-assisted reconstruction from GR8E69. A fixed-size pool with a free list threaded through the unused slots.
// The name follows Frontline's dwi::CFactory; the members' names and the header's are descriptive.
#ifndef GAME_DWI_FACTORY_H
#define GAME_DWI_FACTORY_H
#include "DwiContainers.h"
#include "PlacementNew.h"

namespace dwi {
template <class T> struct CFactory {
    T *storage;
    T *freeList;
    int capacity, used, owned;

#ifdef GAME_WHOLE_FILE
    CFactory(int count, T *buffer) { Init(count, buffer); }

    // The caller may supply the storage. A previous allocation is released only if the pool made it.
    void Init(int count, T *buffer) {
        if (owned)
            DWI_free(storage);
        storage = buffer ? buffer : (T *)AllocateMemory(sizeof(T) * count);
        freeList = 0;
        capacity = count;
        owned = !buffer;
        used = 0;
        int i = count;
        while (i > 0) {
            --i;
            *reinterpret_cast<T **>(storage + i) = freeList;
            freeList = storage + i;
        }
    }
#endif
    T *Allocate() {
        if (used < capacity) {
            T *slot = freeList;
            T *next = *(T **)slot;
            if (slot)
                new (slot) T;
            used++;
            freeList = next;
            return slot;
        }
        return 0;
    }
    void Free(T *slot) {
        used--;
        *(T **)slot = freeList;
        freeList = slot;
    }
};
} // namespace dwi
#endif
