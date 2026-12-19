// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
#include "EAStreamView.h"

int validatehandle(int, STREAMHEADERtag**, TAPSTRUCTtag**);

extern "C" unsigned char* STREAM_get(int handle) {
    STREAMHEADERtag* header;
    TAPSTRUCTtag* stream;
    unsigned char* chunk;
    unsigned int size;
    int remaining;
    unsigned char* next;
    int tag;
    if (validatehandle(handle, &header, &stream) != 0)
        return 0;
    if (stream->size == 0)
        return 0;
    chunk = stream->first;
    size = STREAM_GET32(chunk + 4) & 0xFFFFFF;
    put32(chunk + 4, size);
    MUTEX_lock(header->mutex);
    remaining = stream->size - size;
    stream->size = remaining;
    MUTEX_unlock(header->mutex);
    if (remaining > 0) {
        tag = stream->number << 24;
        next = chunk + size;
        while ((STREAM_GET32(next + 4) & ~0xFFFFFF) != tag) {
            if (STREAM_GET32(next) == -1)
                next = header->chunkStart;
            else {
                size = STREAM_GET32(next + 4) & 0xFFFFFF;
                next += size;
            }
        }
        stream->first = next;
    }
    return chunk;
}
