// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEngMath.h"
#include <string.h>

static inline void Clear(long (&bins)[256]) { memset(bins, 0, sizeof(bins)); }

// Stable byte passes over the stored depth bits, least significant first
// on the big-endian target. Four swaps return the result to entries.
template <int N> void FEObjectSorter<N>::SortObjects() {
    long frequency[256];
    long offset[256];
    FEObjectListEntry *out = scratch;
    FEObjectListEntry *in = entries;
    long bytes = count * sizeof(FEObjectListEntry);
    long j;
    for (int pass = 3; pass >= 0; --pass) {
        Clear(frequency);
        unsigned char *key = (unsigned char *)in + (pass + 4);
        for (j = 0; j < bytes; j += sizeof(FEObjectListEntry))
            ++frequency[key[j]];
        offset[0] = 0;
        for (j = 1; j < 256; ++j)
            offset[j] = offset[j - 1] + frequency[j - 1];
        for (j = 0; j < count; ++j) {
            unsigned char index = key[j * sizeof(FEObjectListEntry)];
            out[offset[index]] = in[j];
            ++offset[index];
        }
        FEObjectListEntry *temp = in;
        in = out;
        out = temp;
    }
}

template void FEObjectSorter<1024>::SortObjects();
