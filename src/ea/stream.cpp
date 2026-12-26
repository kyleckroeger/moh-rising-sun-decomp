// EA's streams (stream.cpp): requests are read into a ring buffer, and its chunks are sorted by type to taps.
// Adapted from the Frontline decompilation (CC0), see docs/research/frontline-runtime.md. STREAMHEADERtag,
// REQUESTSTRUCTtag and STREAMCHUNKHDR are named by the mangled symbols. Their members and the other types are inferred.
#include "EACore.h"
#include <string.h>

/* inferred: a stream request (state, type, file size) */
// Not the REQUESTSTRUCTtag of hlafile.cpp: the symbols give two different types this name.
struct REQUESTSTRUCTtag {
    int index;
    int state;
    REQUESTSTRUCTtag* prev;
    REQUESTSTRUCTtag* next;
    int type;
    char filename[256];
    unsigned char* source;
    int size;
    int id;
    unsigned char* start;
};

struct STREAMHEADERtag;

/* inferred: a chunk type match (id & mask == value) */
struct CHUNKTYPEVIEW {
    int mask;
    int value;
    int type;
};

/* inferred: the chunks buffered for one type */
struct TAPSTRUCTtag {
    STREAMHEADERtag* header;
    int number;
    int size;
    unsigned char* first;
};

struct STREAMHEADERtag {
    int magic;
    MUTEX mutex;
    REQUESTSTRUCTtag* requests;
    int requestCount;
    CHUNKTYPEVIEW* types;
    int typeCount;
    TAPSTRUCTtag* lists;
    int listCount;
    unsigned char* bufferStart;
    unsigned char* chunkStart;
    unsigned char* bufferEnd;
    int state;
    int unknown48;
    int priority;
    int threshold;
    int greedy;
    int buffered;
    unsigned char* read;
    unsigned char* requestStart;
    unsigned char* write;
    REQUESTSTRUCTtag* first;
    REQUESTSTRUCTtag* current;
    REQUESTSTRUCTtag* last;
    REQUESTSTRUCTtag* free;
    char filename[256];
    int handle;
    int position;
    int fileOp;
    int requested;
    int minimum;
};

// A chunk starts with its id and size, little-endian words.
struct STREAMCHUNKHDR {
    unsigned char id[4];
    unsigned char size[4];
};

static inline int STREAM_GET32(const unsigned char* p) {
    return (p[3] << 24) | (p[2] << 16) | (p[1] << 8) | p[0];
}

static inline void put32(unsigned char* p, unsigned int value) {
    p[0] = value;
    p[1] = value >> 8;
    p[2] = value >> 16;
    p[3] = value >> 24;
}

// This file's own small static. The original symbols give it no size, so the build cannot own its storage yet.
extern int requestidcounter;

static void restartstream(STREAMHEADERtag* header, int priority);
static void startnextrequest(STREAMHEADERtag* header, int priority);

// A handle is the address of a tap.
static int validatehandle(int handle, STREAMHEADERtag** header, TAPSTRUCTtag** tap) {
    STREAMHEADERtag* owner;

    if (!handle)
        return 1;
    owner = ((TAPSTRUCTtag*)handle)->header;
    if (owner->magic != 0x4D525453)
        return 1;
    *tap = (TAPSTRUCTtag*)handle;
    *header = owner;
    return 0;
}

// Whether an address lies in the part of the ring from start to end, which may wrap.
static int inbetween(char* start, char* end, char* address) {
    if (start <= end) {
        if (address < start)
            return 0;
        return address < end;
    }
    {
        int result = 0;

        if (address >= start || address < end)
            result = 1;
        return result;
    }
}

// Takes consumed bytes off the count; the stream turns greedy again when that falls below the threshold.
static void decbufferusage(STREAMHEADERtag* header, int amount) {
    int before;
    int after;

    MUTEX_lock(&header->mutex);
    before = header->buffered;
    after = before - amount;
    header->buffered = after;
    MUTEX_unlock(&header->mutex);
    if (before >= header->threshold && after < header->threshold) {
        header->greedy = 1;
        if (header->state == 1)
            FILESYS_priorityop(header->fileOp, header->priority);
    }
}

static REQUESTSTRUCTtag* getfreerequest(STREAMHEADERtag* header) {
    REQUESTSTRUCTtag* request = 0;

    MUTEX_lock(&header->mutex);
    if (header->free) {
        request = header->free;
        header->free = request->next;
        requestidcounter += 256;
        if (!requestidcounter)
            requestidcounter = 256;
        request->index = (request->index & 0xff) | requestidcounter;
    }
    MUTEX_unlock(&header->mutex);
    return request;
}

static void queuerequest(STREAMHEADERtag* header, REQUESTSTRUCTtag* request) {
    request->state = 1;
    request->next = 0;
    MUTEX_lock(&header->mutex);
    if (!header->last) {
        request->prev = header->last;
        header->first = request;
        header->current = request;
        header->last = request;
    } else {
        request->prev = header->last;
        header->last->next = request;
        header->last = request;
    }
    MUTEX_unlock(&header->mutex);
}

static REQUESTSTRUCTtag* locaterequest(STREAMHEADERtag* header, int id) {
    int index = id & 0xff;
    REQUESTSTRUCTtag* request;

    if (index >= header->requestCount)
        return 0;
    request = &header->requests[index];
    if (id != request->index)
        return 0;
    if (!request->state)
        return 0;
    return request;
}

// Unlinks a request from the queue, moving the current one on (or back when it was the last), and puts it on the free list.
static void freerequest(STREAMHEADERtag* header, REQUESTSTRUCTtag* request) {
    if (request == header->first)
        header->first = request->next;
    else
        request->prev->next = request->next;
    if (request == header->last)
        header->last = request->prev;
    else
        request->next->prev = request->prev;
    if (request == header->current) {
        if (!request->next)
            header->current = request->prev;
        else
            header->current = request->next;
    }
    request->state = 0;
    request->next = header->free;
    header->free = request;
}

// A chunk's type by its id, or -2 when no filter takes it.
static int filterchunk(STREAMHEADERtag* header, STREAMCHUNKHDR* chunk) {
    int id = STREAM_GET32(chunk->id);
    int i;

    for (i = 0; i < header->typeCount; i++) {
        CHUNKTYPEVIEW* entry = &header->types[i];

        if ((id & entry->mask) == entry->value)
            return entry->type;
    }
    return -2;
}

// Walks the chunks written for the current request. One whose size word has a high byte is a raw read and gets a header naming
// the request; the request's own chunks are padded to 32 bytes. Chunks of unknown type are marked free (-2); the others get
// their type in the size word's high byte and are added to their tap and the buffered count, which ends greedy mode when it
// crosses the threshold. Returns 1 at the request's end chunk, and stops, leaving the chunk unclaimed, once the request is
// cancelled (state 4).
static int parsechunks(STREAMHEADERtag* header) {
    unsigned char* chunk;
    unsigned char* sizefield;
    REQUESTSTRUCTtag* request;
    int size;
    int type;
    int done;

    request = header->current;
    while (header->write - header->requestStart >= 8) {
        chunk = header->requestStart;
        sizefield = chunk + 4;
        size = STREAM_GET32(sizefield);
        if (size & 0xFF000000) {
            put32(chunk, request->id);
            size = 8;
            sizefield[0] = size;
            sizefield[1] = 0;
            sizefield[2] = 0;
            sizefield[3] = 0;
        }
        if (header->requestStart + size > header->write)
            break;
        if (STREAM_GET32(chunk) == request->id) {
            int rest = (unsigned int)header->requestStart & 31;

            size = ((size + rest + 31) & ~31) - rest;
        }
        type = filterchunk(header, (STREAMCHUNKHDR*)chunk);
        if (type < 0) {
            MUTEX* mutex = &header->mutex;

            MUTEX_lock(mutex);
            done = request->state == 4;
            if (!done) {
                put32(chunk, 0xFFFFFFFE);
                header->requestStart += size;
            }
            MUTEX_unlock(mutex);
        } else {
            int word = size | (type << 24);
            int leavegreedy = 0;

            put32(sizefield, word);
            MUTEX_lock(&header->mutex);
            done = request->state == 4;
            if (!done) {
                TAPSTRUCTtag* list = &header->lists[type - 1];
                int before;
                int after;
                int threshold;

                list->size += size;
                if (list->size == size)
                    list->first = chunk;
                before = header->buffered;
                after = before + size;
                header->buffered = after;
                header->requestStart += size;
                threshold = header->threshold;
                if (before < threshold && after >= threshold)
                    header->greedy = leavegreedy;
            }
            MUTEX_unlock(&header->mutex);
        }
        if (done) {
            if (STREAM_GET32(chunk) != request->id) {
                int rest = (unsigned int)header->requestStart & 31;

                size = ((size + rest + 31) & ~31) - rest;
                put32(chunk + 4, size | (type << 24));
            }
            break;
        }
        if (STREAM_GET32(chunk) == request->id)
            return 1;
    }
    return 0;
}

// Records the opened handle and restarts the stream.
static void opencallback(int, int, void* data) {
    STREAMHEADERtag* header = (STREAMHEADERtag*)data;

    header->handle = FILESYS_completeop(header->fileOp);
    if (header->handle)
        restartstream(header, header->priority);
}

// Opens the stream's next file.
static void closecallback(int, int, void* data) {
    STREAMHEADERtag* header = (STREAMHEADERtag*)data;

    FILESYS_completeop(header->fileOp);
    header->fileOp = FILESYS_open(header->filename, 1, header->priority, header);
    if (header->fileOp)
        FILESYS_callbackop(header->fileOp, opencallback);
}

// Adds the bytes read to the file position and the write pointer and parses the new chunks. When this request is finished
// (its whole file read, a short read, or its end chunk parsed) it is marked done and the next one starts.
static void readcallback(int, int, void* data) {
    STREAMHEADERtag* header = (STREAMHEADERtag*)data;
    REQUESTSTRUCTtag* request = header->current;
    int done;
    int count;
    int parsed;

    if (request->type == 1) {
        count = header->requested;
        done = header->position + count >= request->size;
    } else {
        count = FILESYS_completeop(header->fileOp);
        done = count < header->requested;
    }
    header->position += count;
    header->write += count;
    parsed = parsechunks(header);
    if (request->state == 4) {
        startnextrequest(header, header->priority);
    } else if (done || parsed) {
        MUTEX_lock(&header->mutex);
        if (request->state != 4)
            request->state = 3;
        MUTEX_unlock(&header->mutex);
        startnextrequest(header, header->priority);
    } else {
        restartstream(header, header->priority);
    }
}

// Moves to the next queued request, or marks the stream idle. Another file is opened first, after closing the old one.
static void startnextrequest(STREAMHEADERtag* header, int priority) {
    REQUESTSTRUCTtag* request = 0;
    int idle;

    MUTEX_lock(&header->mutex);
    if (!header->current)
        idle = 1;
    else if (header->current->state == 1)
        idle = 0;
    else if (!header->current->next)
        idle = 1;
    else {
        header->current = header->current->next;
        idle = 0;
    }
    if (idle) {
        header->state = 0;
    } else {
        request = header->current;
        request->start = header->requestStart;
        request->state = 2;
    }
    MUTEX_unlock(&header->mutex);
    if (idle)
        return;
    header->write = header->requestStart;
    if (request->type == 1) {
        header->position = 0;
    } else {
        header->position = request->size;
        if (strcmp(request->filename, header->filename)) {
            strcpy(header->filename, request->filename);
            if (!header->handle) {
                header->fileOp = FILESYS_open(header->filename, 1, priority, header);
                if (header->fileOp)
                    FILESYS_callbackop(header->fileOp, opencallback);
            } else {
                header->fileOp = FILESYS_close(header->handle, priority, header);
                if (header->fileOp)
                    FILESYS_callbackop(header->fileOp, closecallback);
            }
            return;
        }
    }
    restartstream(header, priority);
}

// Skips consumed chunks (an id of -1 wraps to the chunk start, -2 skips its length), frees finished requests whose data left
// the unread part of the ring, and finds the free space, moving the partial request to the buffer start behind a wrap marker
// when the tail is too short. Then it copies the next part of a memory request or starts a file read. The stream is stalled
// (state 2) while there is too little room.
static void restartstream(STREAMHEADERtag* header, int priority) {
    unsigned char* read;
    unsigned char* marker;
    int space;
    int length;
    REQUESTSTRUCTtag* request;

    while (header->read != header->requestStart) {
        marker = header->read;
        int id = STREAM_GET32(marker);

        if (id == -1)
            header->read = header->chunkStart;
        else if (id == -2)
            header->read += STREAM_GET32(header->read + 4);
        else
            break;
    }
    MUTEX_lock(&header->mutex);
    for (;;) {
        REQUESTSTRUCTtag* first = header->first;
        REQUESTSTRUCTtag* next = first->next;
        if (!next || next->state == 1)
            break;
        if (inbetween((char*)header->read, (char*)header->write, (char*)next->start - 1))
            break;
        freerequest(header, first);
    }
    MUTEX_unlock(&header->mutex);
    if (header->read > header->write) {
        space = header->read - header->write - 33;
    } else {
        space = header->bufferEnd - header->write - 32;
        if (space < header->minimum) {
            length = header->write - header->requestStart;
            if (header->current->type == 1) {
                if (header->read - header->chunkStart < length + 1) {
                    header->state = 2;
                    return;
                }
            } else if (header->read - header->chunkStart - 32 < length + 1) {
                header->state = 2;
                return;
            }
            // For disc requests, align the write cursor after copying the pending bytes.
            if (length % 32 == 0 || header->current->type == 1)
                header->chunkStart = header->bufferStart;
            else
                header->chunkStart = header->bufferStart - (length % 32 - 32);
            MEM_copy(header->chunkStart, header->requestStart, length);
            marker = header->requestStart;
            put32(marker, -1);
            put32(marker + 4, 8);
            marker = header->chunkStart;
            header->requestStart = marker;
            header->write = marker + length;
            read = header->read;
            if (STREAM_GET32(read) == -1) {
                header->read = marker;
                space = header->bufferEnd - header->write - 32;
            } else {
                space = read - header->write - 1;
            }
        }
    }
    if (space < header->minimum) {
        header->state = 2;
        return;
    }
    request = header->current;
    if (request->type == 1) {
        if (header->position + space > request->size)
            header->requested = request->size - header->position;
        else
            header->requested = space;
        MEM_copy(header->write, request->source, header->requested);
        request->source += header->requested;
        readcallback(0, 0, header);
    } else {
        header->requested = header->minimum;
        header->fileOp = FILESYS_read(header->handle, header->position, header->write, header->requested, priority, header);
        if (header->fileOp)
            FILESYS_callbackop(header->fileOp, readcallback);
    }
}

// The memory a stream needs besides its buffer, with 32 bytes for aligning that.
int STREAM_overhead(int requests, int types, int taps) {
    int typesize = types * sizeof(CHUNKTYPEVIEW);
    int tapsize = taps * sizeof(TAPSTRUCTtag);

    int base = typesize + sizeof(STREAMHEADERtag);

    return requests * sizeof(REQUESTSTRUCTtag) + base + tapsize + 32;
}

// Checks the limits (a buffer of at least 6 KB, 2 to 256 requests, 1 to 16 chunk types, no more taps than types) and lays the
// header, the tables and the aligned buffer out in the given memory. The handle is the first tap.
int STREAM_create(int requests, int types, int taps, void* memory, int size) {
    STREAMHEADERtag* header = (STREAMHEADERtag*)memory;
    int buffer = size - STREAM_overhead(requests, types, taps);
    unsigned char* start;
    int i;

    if (buffer < 6144 || requests < 2 || requests > 256 || (unsigned int)(types - 1) > 15 || taps < 1 || taps > types)
        return 0;
    header->magic = 0x4D525453;
    MUTEX_create(&header->mutex);
    header->requests = (REQUESTSTRUCTtag*)(header + 1);
    header->requestCount = requests;
    header->types = (CHUNKTYPEVIEW*)(header->requests + requests);
    header->typeCount = types;
    header->lists = (TAPSTRUCTtag*)(header->types + types);
    header->listCount = taps;
    start = (unsigned char*)(((unsigned int)(header->lists + taps) & ~31) + 32);
    header->bufferStart = start;
    header->chunkStart = start;
    header->bufferEnd = (unsigned char*)memory + size;
    header->state = 0;
    header->unknown48 = 150;
    header->priority = 50;
    header->threshold = 0;
    header->greedy = 0;
    header->buffered = 0;
    header->read = start;
    header->requestStart = start;
    header->write = start;
    header->first = 0;
    header->current = 0;
    header->last = 0;
    header->free = header->requests;
    MEM_clear(header->filename, 255);
    header->handle = 0;
    if (buffer < 16384)
        header->minimum = 2048;
    else if (buffer < 32768)
        header->minimum = 4096;
    else if (buffer < 65536)
        header->minimum = 8192;
    else if (buffer < 131072)
        header->minimum = 16384;
    else
        header->minimum = 32768;
    for (i = 0; i < requests; i++) {
        REQUESTSTRUCTtag* request = &header->requests[i];

        request->index = i;
        request->state = 0;
        request->next = &header->requests[i + 1];
    }
    header->requests[requests - 1].next = 0;
    for (i = 0; i < types; i++) {
        CHUNKTYPEVIEW* type = &header->types[i];

        type->mask = 0;
        type->value = 0;
        type->type = 1;
    }
    for (i = 0; i < taps; i++) {
        TAPSTRUCTtag* tap = &header->lists[i];

        tap->header = header;
        tap->number = i + 1;
        tap->size = 0;
    }
    return (int)header->lists;
}

// Sets a chunk type's match and its tap (or -1 or -2) while the stream is idle. The last type only matches everything.
void STREAM_setfilter(int handle, int type, int mask, int value, int tap) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;
    CHUNKTYPEVIEW* entry;

    if (validatehandle(handle, &header, &stream) != 0)
        return;
    if (type < 1 || type > header->typeCount)
        return;
    if (type == header->typeCount && (mask | value) != 0)
        return;
    if ((tap < 1 && tap != -1 && tap != -2) || tap > header->listCount)
        return;
    if (header->state != 0)
        return;
    entry = &header->types[type - 1];
    entry->mask = mask;
    entry->value = value;
    entry->type = tap;
}

// Kills the stream, waits until it stops reading (running the sync tasks on the owning thread) and closes the file.
void STREAM_destroy(int handle) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;

    if (validatehandle(handle, &header, &stream) != 0)
        return;
    STREAM_kill(handle);
    while (header->state == 1) {
        if (THREAD_iscurrent(0))
            SYNCTASK_run(0);
        THREAD_yield(0);
    }
    header->magic = 0;
    MUTEX_destroy(&header->mutex);
    if (header->handle)
        FILESYS_closesync(header->handle, 100);
}

void STREAM_setpriority(int handle, int priority, int priorityClass) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;
    if (validatehandle(handle, &header, &stream) == 0) {
        header->unknown48 = priority;
        header->priority = priorityClass;
    }
}

void STREAM_setgreedylevel(int handle, int level) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;
    if (validatehandle(handle, &header, &stream) == 0) {
        int old = header->threshold;
        int now;
        int was;
        header->threshold = level;
        now = header->buffered < level;
        was = header->buffered < old;
        if (was != now)
            STREAM_setgreedystate(handle, now);
    }
}

void STREAM_setgreedystate(int handle, int state) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;
    if (validatehandle(handle, &header, &stream) == 0) {
        header->greedy = state;
        if (state && header->state == 1)
            FILESYS_priorityop(header->fileOp, header->priority);
    }
}

void* STREAM_taphandle(int handle, int tap) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;
    if (validatehandle(handle, &header, &stream) != 0)
        return 0;
    if (tap < 1 || tap > header->listCount)
        return 0;
    return &header->lists[tap - 1];
}

int STREAM_queuefile(int handle, const char* name, int size, int id) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;
    REQUESTSTRUCTtag* request;
    int state;
    int error = validatehandle(handle, &header, &stream);

    if (error)
        return 0;
    request = getfreerequest(header);
    if (request == 0)
        return 0;
    request->type = 0;
    strncpy(request->filename, name, 254);
    request->size = size;
    request->id = id;
    queuerequest(header, request);
    MUTEX_lock(&header->mutex);
    state = header->state;
    if (state == 0)
        header->state = 1;
    MUTEX_unlock(&header->mutex);
    if (state == 0) {
        if (header->greedy)
            startnextrequest(header, header->priority);
        else
            startnextrequest(header, header->unknown48);
    }
    return request->index;
}

int STREAM_queuemem(int handle, unsigned char* data, int size, int id) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;
    REQUESTSTRUCTtag* request;
    int state;

    if (validatehandle(handle, &header, &stream) != 0)
        return 0;
    request = getfreerequest(header);
    if (request == 0)
        return 0;
    if (size == 0) {
        unsigned char* chunk = data;

        int value;

        for (value = STREAM_GET32(chunk); value != id; value = STREAM_GET32(chunk)) {
            unsigned char* sizefield = chunk + 4;
            int length = STREAM_GET32(sizefield);

            chunk += length;
            size += length;
        }
        {
            unsigned char* sizefield = chunk + 4;

            size += STREAM_GET32(sizefield);
        }
    }
    request->type = 1;
    request->source = data;
    request->size = size;
    request->id = id;
    queuerequest(header, request);
    MUTEX_lock(&header->mutex);
    state = header->state;
    if (state == 0)
        header->state = 1;
    MUTEX_unlock(&header->mutex);
    if (state == 0)
        startnextrequest(header, 0);
    return request->index;
}

void STREAM_cancelrequest(int handle, int requestHandle) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;
    unsigned char* chunk;
    unsigned char* read = 0;
    unsigned char* start = 0;
    unsigned char* end = 0;
    int size;
    int type;
    int i;
    int done;
    REQUESTSTRUCTtag* request;
    int word;

    if (validatehandle(handle, &header, &stream) != 0)
        return;
    MUTEX_lock(&header->mutex);
    request = locaterequest(header, requestHandle);
    if (!request || request->state == 4) {
        done = 1;
    } else if (request->state == 1) {
        freerequest(header, request);
        done = 1;
    } else {
        request->state = 4;
        read = header->read;
        if (request == header->first)
            start = read;
        else
            start = request->start;
        if (!request->next || request->next->state == 1)
            end = header->requestStart;
        else
            end = request->next->start;
        done = 0;
    }
    MUTEX_unlock(&header->mutex);
    if (done)
        return;
    for (i = 0; i < header->listCount; i++) {
        stream = &header->lists[i];
        if (stream->size <= 0)
            continue;
        if (inbetween((char*)read, (char*)start, (char*)stream->first)) {
            type = stream->number << 24;
            chunk = start;
            while (chunk != end) {
                if (STREAM_GET32(chunk) == -1) {
                    chunk = header->chunkStart;
                } else {
                    unsigned char* sizefield = chunk + 4;

                    word = STREAM_GET32(sizefield);
                    size = word & 0xFFFFFF;
                    if ((word & ~0xFFFFFF) == type) {
                        signed char* id = (signed char*)chunk;

                        MUTEX_lock(&header->mutex);
                        stream->size -= size;
                        MUTEX_unlock(&header->mutex);
                        decbufferusage(header, size);
                        id[0] = -2;
                        id[1] = -1;
                        id[2] = -1;
                        id[3] = -1;
                        put32(sizefield, size);
                    }
                    chunk += size;
                }
            }
        } else if (inbetween((char*)start, (char*)end, (char*)stream->first)) {
            do {
                chunk = STREAM_get((int)stream);
                STREAM_release((int)stream, chunk);
            } while (stream->size > 0 && inbetween((char*)start, (char*)end, (char*)stream->first));
        }
    }
}

void STREAM_kill(int handle) {
    STREAMHEADERtag* header;
    TAPSTRUCTtag* stream;
    unsigned int size = 0;
    unsigned char* chunk;
    REQUESTSTRUCTtag* request;
    STREAMHEADERtag* owner;
    STREAMHEADERtag* scan;
    volatile STREAMHEADERtag* tail;
    int i;

    if (validatehandle(handle, &header, &stream) != 0)
        return;
    request = header->last;
    if (!request)
        return;
    while ((unsigned int)(request->state - 1) <= 1) {
        STREAM_cancelrequest(handle, request->index);
        request = header->last;
    }
    owner = header;
    while (owner->first != owner->current) {
        freerequest(owner, owner->first);
        owner = header;
    }
    header->current->state = 4;
    for (i = 0; i < header->listCount; i++)
        header->lists[i].size = 0;
    decbufferusage(header, header->buffered);
    scan = header;
    chunk = scan->read;
    while (chunk != scan->requestStart) {
        if (STREAM_GET32(chunk) == -1) {
            chunk = scan->chunkStart;
        } else {
            unsigned char* sizefield = chunk + 4;
            signed char* id = (signed char*)chunk;

            size = STREAM_GET32(sizefield) & 0xFFFFFF;
            id[0] = -2;
            id[1] = -1;
            id[2] = -1;
            id[3] = -1;
            put32(sizefield, size);
            chunk += size;
        }
        scan = header;
    }
    tail = header;
    if (tail->state == 2) {
        if (chunk == tail->chunkStart) {
            tail->requestStart = tail->bufferStart;
            tail->chunkStart = tail->requestStart;
        } else {
            int pad = 32 - ((unsigned int)tail->requestStart & 31);
            unsigned char* sizefield;

            if (pad == 32)
                pad = 0;
            chunk = (unsigned char*)tail->requestStart - size;
            size += pad;
            sizefield = chunk + 4;
            put32(sizefield, size);
            tail = header;
            tail->requestStart += pad;
        }
        header->state = 0;
    }
}

unsigned char* STREAM_get(int handle) {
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
    MUTEX_lock(&header->mutex);
    remaining = stream->size - size;
    stream->size = remaining;
    MUTEX_unlock(&header->mutex);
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

void STREAM_release(int handle, unsigned char* chunk) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;
    int state;
    signed char* id;
    unsigned char* sizefield;

    if (validatehandle(handle, &header, &stream) != 0)
        return;
    if (chunk < header->chunkStart || chunk > (unsigned char*)header->bufferEnd - 8)
        return;
    if (STREAM_GET32(chunk) == -2)
        return;
    id = (signed char*)chunk;
    id[0] = -2;
    id[1] = -1;
    id[2] = -1;
    id[3] = -1;
    sizefield = chunk + 4;
    decbufferusage(header, STREAM_GET32(sizefield));
    MUTEX_lock(&header->mutex);
    state = header->state;
    if (state == 2)
        header->state = 1;
    MUTEX_unlock(&header->mutex);
    if (state == 2) {
        if (header->greedy)
            restartstream(header, header->priority);
        else
            restartstream(header, header->unknown48);
    }
}

void* STREAM_gettable(int handle) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;
    if (validatehandle(handle, &header, &stream) != 0)
        return 0;
    return (void*)stream->size;
}

int STREAM_state(int handle) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;
    if (validatehandle(handle, &header, &stream) != 0)
        return 0;
    return header->state;
}

int STREAM_isendofstream(int handle) {
    STREAMHEADERtag* header;
    TAPSTRUCTtag* stream;
    int result;
    if (validatehandle(handle, &header, &stream) != 0)
        return 0;
    result = 0;
    if (header->state == 0 && stream->size == 0)
        result = 1;
    return result;
}

int STREAM_buffersize(int handle) {
    TAPSTRUCTtag* stream;
    STREAMHEADERtag* header;
    if (validatehandle(handle, &header, &stream) != 0)
        return 0;
    return header->bufferEnd - header->bufferStart;
}
