// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"

extern "C" int BIG_count(void *);
extern int MVDExists;

namespace dwi {
    extern const unsigned int dwi_prime_list[27];
}
extern "C" void *DWI_allocalign(const char *, unsigned int, int, int);

static inline unsigned int NextPrime(unsigned int size) {
    const unsigned int *first = dwi::dwi_prime_list;
    const unsigned int *last = first + 27;
    for (; first != last; ++first) {
        unsigned int prime = *first;
        if (prime >= size)
            return prime;
    }
    return dwi::dwi_prime_list[26];
}

// Writes through the reference; the compiler then keeps it ordered against global loads.
static inline void SetKey(char *&key, char *value) {
    key = value;
}

inline void FileRepository::Init(unsigned int count) {
    capacity = count;
    entries = (Entry *)DWI_allocalign("source/tl/dwi_memory.h:56",
                                     (capacity + 2) * sizeof(Entry), 16, 1024) + 1;
    for (Entry *e = entries; e != entries + capacity; ++e)
        SetKey(e->key, (char *)-1);
    // The two sentinel entries sit just outside the usable interval.
    SetKey(entries[-1].key, (char *)-2);
    SetKey(entries[capacity].key, (char *)-2);
    used = 0;
}

static int TLT_Load_InitRepository() {
    int count = BIG_count(g_toilet.levelBigFile);
    g_toilet.levelFiles.Init(NextPrime(count + 1));
    if (!MVDExists)
        return 1;
    count = BIG_count(g_toilet.mvdBigFile);
    g_toilet.mvdFiles.Init(NextPrime(count + 1));
    return 1;
}
