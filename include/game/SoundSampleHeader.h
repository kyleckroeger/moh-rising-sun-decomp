// Shared inferred GR8E69 sample and tag views from spat2hdr.c and sgparse.cpp.
#ifndef GAME_SOUND_SAMPLE_HEADER_H
#define GAME_SOUND_SAMPLE_HEADER_H

struct SNDTAGINFO {
    unsigned char* p;
    int tag;
    int value;
    unsigned char* data;
    unsigned int length;
};

struct TAGGEDPATCH;

namespace Sndgendef {
struct GENTAGGEDPATCH;
}

struct SNDSAMPLEFORMAT {
    unsigned short rate;
    unsigned char channels;
    unsigned char bits;
};

struct SNDSAMPLEATTR {
    unsigned char field00[2];
    unsigned char field02;
    unsigned char field03[2];
    unsigned char field05;
    unsigned char field06;
    unsigned char field07;
    unsigned short flags;
    unsigned char field0a[2];
    unsigned short pan[6];
    void* data[6];
    unsigned int length[6];
    unsigned char* extra[4];
    unsigned int extraLength[4];
};

struct SNDSAMPLEDESC {
    int field00;
    int address[6];
};

extern "C" {
void* memset(void*, int, unsigned long);
void SND_attrsetdef(SNDSAMPLEATTR*);
void SNDI_memcpy(void*, const void*, int);
}

int SNDI_gettag(SNDTAGINFO*);

#endif
