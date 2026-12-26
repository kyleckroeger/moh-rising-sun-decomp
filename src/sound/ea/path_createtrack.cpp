// A fragment of the music path player (path.c): PATH_createtrack is
// PATH_createtrackfrombuf without a bank's data.
#include "PathTrack.h"

int PATH_createtrack(unsigned int handle, int slot, char* name, unsigned int latency, SNDPLAYOPTS* opts, int count,
                     int streamSize, char* buffer, int size) {
    return PATH_createtrackfrombuf(handle, slot, name, latency, opts, count, streamSize, buffer, size, 0);
}
