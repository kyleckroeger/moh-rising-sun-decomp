// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEngStrings.h"

template <class T> void CopyString(short *out, const T *in, unsigned long capacity) {
    if (out && capacity) {
        if (in) {
            unsigned long i = 0;
            --capacity; // Room for the terminator.
            while (*in) {
                if (capacity == i) break;
                *out++ = *in++;
                i++;
            }
        }
        *out = 0;
    }
}

template void CopyString<short>(short *, const short *, unsigned long);
