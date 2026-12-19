#ifndef GAME_FILE_READ_REQUEST_H
#define GAME_FILE_READ_REQUEST_H

// Inferred filedev.cpp views for the read path. Source and offset evidence in
// docs/research/frontline-runtime.md. A disc record and a host fd share +0x108.
struct DVDFileInfo {
    unsigned char unknown00[60];
};

struct HANDLE_def {
    volatile int type;
    char name[260];
    union {
        int file;
        DVDFileInfo dvd;
    };
};

struct READREQUEST {
    int state;
    int dest;
    int offset;
    int size;
    int destAlignedDown;
    int destAlignedUp;
    int destEnd;
    int destEndAligned;
    int offsetAligned;
    int offsetAlignedUp;
    int offsetEnd;
    int offsetEndAligned;
    int misalign;
    int headLength;
    int queued;
    HANDLE_def* handle;
    void* buffer;
    volatile int requestOffset;
    volatile int requestSize;
    unsigned char unknown4c[20];
    char temp[32768] __attribute__((aligned(32)));
};

extern READREQUEST gCurRead;
extern char ReadFileThreadMsgQ[];

#endif
