// AI-assisted GR8E69 reconstruction. See docs/research/ea-audio-service.md.
#ifndef GAME_SOUND_BANK_ASYNC_H
#define GAME_SOUND_BANK_ASYNC_H

// Async load and read views from sbasync.cpp, with the observed bank
// header fields for patch resolution. Each patch offset is relative to
// its own entry. The number of entries is stored at header offset 6.
struct SndBankReadView {
    int op;
    int download;
    char* buffer;
    signed char state;
    unsigned char unknown0d[3];
};

struct SndBankHeaderView {
    unsigned char unknown00[6];
    unsigned short count;
    int headersize;
    int datasize;
    int size;
    unsigned int patches[1];
};

struct SndBankLoadView {
    int state;
    int aborted;
    int opened;
    int background;
    int openOp;
    int closeOp;
    SndBankHeaderView* header;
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
