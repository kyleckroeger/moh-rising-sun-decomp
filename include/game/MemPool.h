#ifndef GAME_MEM_POOL_H
#define GAME_MEM_POOL_H
// AI-assisted GR8E69 reconstruction. See docs/Memory.md.

struct MemPool {
    char *memory;           // +0x00
    unsigned int *freeBits; // +0x04; one set bit per free element.
    int count;              // +0x08
    int freeWordCount;      // +0x0c
    int used;               // +0x10
    int elementWords;       // +0x14

    MemPool() {}

    // Inferred from its label, which names this header. Both definitions are with their only user, MallocInit.cpp, because the
    // other file that includes this has no such label in its pool.
    void Init(int width, int elements);
    void Reset();

    bool Contains(void *p) const {
        return (char *)p >= memory && (char *)p < memory + count * elementWords * 4;
    }

    // Search from the low bit of the first free word. A miss leaves this pool unchanged.
    void *Allocate() {
        for (int i = 0; i < freeWordCount; ++i) {
            unsigned int *wordPtr = freeBits + i;
            unsigned int &word = *wordPtr;
            if (word) {
                for (int bit = 0; bit < 32; ++bit) {
                    unsigned int mask = 1u << bit;
                    if (word & mask) {
                        word &= ~mask;
                        ++used;
                        return memory + (32 * i + bit) * elementWords * 4;
                    }
                }
            }
        }
        return 0;
    }

    bool Release(void *p) {
        if ((char *)p >= memory && (char *)p < memory + count * elementWords * 4) {
            int index = (int *)p - (int *)memory;
            index /= elementWords;
            int group = index / 32;
            int bit = index % 32;
            freeBits[group] |= 1u << bit;
            --used;
            return true;
        }
        return false;
    }
};

extern MemPool g_smallPool[];
#endif
