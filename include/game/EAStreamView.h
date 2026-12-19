#ifndef GAME_EA_STREAM_VIEW_H
#define GAME_EA_STREAM_VIEW_H

// Same member views as the existing stream_tail.cpp. See docs/research/frontline-runtime.md.
/* inferred: a stream request (state, type, file size) */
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
    unsigned char mutex[28];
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

static inline int STREAM_GET32(unsigned char* p) {
    return (p[3] << 24) | (p[2] << 16) | (p[1] << 8) | p[0];
}

static inline void put32(unsigned char* p, unsigned int value) {
    p[0] = value;
    p[1] = value >> 8;
    p[2] = value >> 16;
    p[3] = value >> 24;
}

extern "C" {
void MUTEX_lock(void*);
void MUTEX_unlock(void*);
}

#endif
