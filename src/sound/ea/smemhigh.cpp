// SNDMEM_gethighwater: the highest share (percent) of sound memory in use.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDGlobals.h"

extern "C" int SNDMEM_gethighwater(void) {
    SNDMEMPOOLVIEW* pool = sndgs.pool;
    int size = pool->size;

    return (size - pool->lowest) * 100 / size;
}
