// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

int cSoundMan::SearchForAlias(unsigned int crc) {
    short low = 0;
    short high = rowCount - 1;
    short middle = 0;

    while (low <= high) {
        middle = (low + high) / 2;
        if (aliases[middle].crc == crc) break;
        if (aliases[middle].crc > crc) high = middle - 1;
        else low = middle + 1;
    }
    if (low <= high) return middle;
    return -1;
}
