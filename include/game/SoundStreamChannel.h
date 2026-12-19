#ifndef GAME_SOUND_STREAM_CHANNEL_H
#define GAME_SOUND_STREAM_CHANNEL_H

#include "SoundPacket.h"
#include "SoundPlayOptions.h"

// GR8E69 stream views from sst_stream.cpp. Only the fields accessed here
// are named, and the member names and callback signatures are inferred.
struct SNDSAMPLEATTR {
    short unknown00;
    unsigned char unknown02;
    unsigned char unknown03;
    unsigned char unknown04;
    unsigned char unknown05;
    unsigned char unknown06;
    unsigned char unknown07;
    unsigned short unknown08;
    unsigned short unknown0a;
    int unknown0c[3];
    void* buffer[6];
    int size[6];
    unsigned int event[4];
    int eventData[4];
};

struct SNDLINKNODE {
    SNDLINKNODE* next;
    unsigned char unknown04[8];
    int handle;
    unsigned int rate;
    volatile unsigned int done;
    volatile unsigned int total;
    volatile unsigned int left;
    volatile int hold;
    unsigned char started;
    unsigned char patchdata[1];
};

struct SNDLINKLIST {
    SNDLINKNODE* head;
    SNDLINKNODE* tail;
    int count;
};

struct SNDSTREAMCHANNEL {
    int handle;
    volatile int voice;
    volatile int player;
    volatile int serial;
    signed char state;
    volatile unsigned char external;
    unsigned char unknown012[2];
    SNDSAMPLEFORMAT format;
    SNDSAMPLEFORMAT newFormat;
    SNDSAMPLEATTR attr;
    SNDSAMPLEATTR newAttr;
    SNDPLAYOPTS opts;
    unsigned char filter[16];
    void* filterSet;
    unsigned char unknown118[4];
    SNDLINKLIST active;
    SNDLINKLIST finished;
    SNDLINKNODE* current;
};

typedef char SoundStreamSizeCheck[sizeof(SNDSTREAMCHANNEL) == 312 ? 1 : -1];
typedef char SoundRequestSizeCheck[sizeof(SNDLINKNODE) == 40 ? 1 : -1];

extern "C" void* sndss[];
void SNDLINKI_push(SNDLINKLIST*, SNDLINKNODE*);
extern "C" void* memset(void*, int, unsigned long);

#endif
