// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

#ifdef DECOMP_COMPARE
int cSoundMan::SearchForAlias(unsigned int crc) {
    short low = 0, high = rowCount - 1, middle;
    while (low <= high) {
        middle = (low + high) / 2;
        if (aliases[middle].crc == crc) break;
        if (crc < aliases[middle].crc) high = middle - 1;
        else low = middle + 1;
    }
    if (low <= high) return middle;
    return -1;
}
#endif
