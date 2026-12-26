// EA's sound memory manager (smemman.c). The pool is laid out in caller memory with a table of (offset, size)
// allocation records at its end; the table grows downward, so the count is negative. SNDMEMI_constrain limits a gap to
// what the pool's free size allows, SNDMEMI_init lays the pool out (data 16-byte aligned after a 24-byte header),
// SNDMEMI_allocz takes the first gap between records large enough for the rounded size and moves the lower records
// down, and SNDMEMI_free drops a block's record and closes the table up. The function names come from the symbols; the
// pool and record views are inferred. The records are reached through byte offsets, which puts the table base first in
// the additions.
#include "SNDGlobals.h"

extern "C" int SNDMEM_gethighwater();

void SNDMEMI_constrain(unsigned int* start, int* gap) {
    if (*start + *gap > sndgs.pool->free)
        *gap = sndgs.pool->free - *start;
}

void SNDMEMI_init(void* memory, int size) {
    sndgs.pool = (SNDMEMPOOLVIEW*)memory;
    ((SNDMEMPOOLVIEW*)memory)->size = size;
    sndgs.pool->records = (SNDMEMRECORDVIEW*)((char*)memory + size - 8);
    sndgs.pool->base = (char*)memory + 24;
    sndgs.pool->base += 15;
    sndgs.pool->base = (char*)((int)sndgs.pool->base & ~15);
    size -= 15;
    sndgs.pool->free = size - 32;
    sndgs.pool->lowest = size;
}

int SNDMEMI_restore() {
    return SNDMEM_gethighwater();
}

void* SNDMEMI_allocz(int size) {
    int i = 0;
    int aligned = size + 15;
    unsigned int start;
    int gap;
    SNDMEMRECORDVIEW* prev;

    aligned &= ~15;
    if (sndgs.pool->count == 0) {
        start = 0;
        gap = sndgs.pool->free;
        SNDMEMI_constrain(&start, &gap);
        if (aligned <= gap)
            goto found;
        goto fail;
    } else {
        for (; i > sndgs.pool->count; i--) {
            int index = i * 8;
            char* records = (char*)sndgs.pool->records;

            if (i == 0) {
                start = i;
                gap = *(unsigned int*)(records + index);
            } else {
                int previous = index + 8;

                prev = (SNDMEMRECORDVIEW*)(records + previous);
                start = *(unsigned int*)(records + previous) + prev->size;
                gap = *(unsigned int*)(records + index) - start;
            }
            SNDMEMI_constrain(&start, &gap);
            if (aligned <= gap) {
                int j;

                for (j = sndgs.pool->count; j < i; j++)
                    sndgs.pool->records[j] = sndgs.pool->records[j + 1];
                goto found;
            }
        }
        {
            int previous = i * 8 + 8;
            char* records = (char*)sndgs.pool->records;

            prev = (SNDMEMRECORDVIEW*)(records + previous);
            start = *(unsigned int*)(records + previous) + prev->size;
        }
        gap = sndgs.pool->free - start;
        SNDMEMI_constrain(&start, &gap);
        if (aligned > gap)
            goto fail;
    }
found:
    {
        char* record = (char*)sndgs.pool->records + i * 8;

        *(unsigned int*)record = start;
        ((SNDMEMRECORDVIEW*)record)->size = aligned;
    }
    sndgs.pool->count--;
    sndgs.pool->free -= 8;
    {
        int remaining = sndgs.pool->free - (start + aligned);
        void* result = sndgs.pool->base + start;

        if (remaining < sndgs.pool->lowest)
            sndgs.pool->lowest = remaining;
        return result;
    }
fail:
    return 0;
}

void SNDMEMI_free(void* memory) {
    int i = 0;
    unsigned int offset = (char*)memory - sndgs.pool->base;

    for (; i > sndgs.pool->count; i--) {
        int index = i * 8;

        if (*(unsigned int*)((char*)sndgs.pool->records + index) == offset) {
            sndgs.pool->count++;
            sndgs.pool->free += 8;
            for (; i > sndgs.pool->count; i--)
                sndgs.pool->records[i] = sndgs.pool->records[i - 1];
            return;
        }
    }
}
