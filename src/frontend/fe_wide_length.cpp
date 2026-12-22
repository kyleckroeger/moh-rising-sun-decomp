// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEngStrings.h"
unsigned long GetStringLength(const short *text) {
    if (!text) return 0;
    unsigned long length = 0;
    while (text[length]) ++length;
    return length;
}
