// MEM_move: copy that allows overlap (backwards when the destination starts
// inside the source).
#include "EACore.h"

extern "C" {
void MEM_move(char* dest, const char* source, int size) {
    if (dest <= source || dest >= source + size) {
        MEM_copy(dest, source, size);
    } else {
        source += size;
        dest += size;

        while (size--)
            *--dest = *--source;
    }
}
}
