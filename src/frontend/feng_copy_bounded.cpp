// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#if defined(DECOMP_COMPARE)
#include "FEngStrings.h"

template <class T> void CopyString(short *out, const T *in, unsigned long capacity) {
    if (out && capacity) {
        if (in) {
            unsigned long i = 0;
            while (*in && i != capacity - 1) {
                *out++ = *in++;
                ++i;
            }
        }
        *out = 0;
    }
}

template void CopyString<short>(short *, const short *, unsigned long);
#endif
