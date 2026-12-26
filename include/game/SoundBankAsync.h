// AI-assisted GR8E69 reconstruction. See docs/research/ea-audio-service.md.
#ifndef GAME_SOUND_BANK_ASYNC_H
#define GAME_SOUND_BANK_ASYNC_H

#include "SNDBank.h"

// The state of an asynchronous bank load (sbasync.c, sbasyncp.c): a ring of four
// reads, each downloaded to sound memory. All names but sndbas are inferred.
struct SndBankReadView {
    int op;
    int download;
    char* buffer;
    signed char state;
    unsigned char unknown0d[3];
};

struct SndBankLoadView {
    int state;
    int aborted;
    int opened;
    int background;
    int openOp;
    int closeOp;
    BANKVER5* header;
    void* (*alloc)(int);
    int fileOffset;
    int file;
    int partial;
    int size;
    int headerRemaining;
    char* dest;
    int destOffset;
    int remaining;
    unsigned short chunkSize;
    unsigned short bank;
    unsigned short issued;
    unsigned short completed;
    unsigned short downloaded;
    unsigned short downloadBase;
    SndBankReadView reads[4];
};

struct SndBankAsyncView {
    SndBankLoadView* load;
    int priority;
    int error;
};

extern SndBankAsyncView sndbas;

#endif
