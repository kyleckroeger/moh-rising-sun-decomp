// AI-assisted reconstruction from GR8E69; see docs/Script.md.
#ifndef GAME_CRC_H
#define GAME_CRC_H

// Seven-word storage established by the 28-byte animated-texture allocation,
// initialization and three CCRC methods. Member names are descriptive; the
// original constructors, access control and return-type spelling are unknown.
class CCRC {
  public:
    unsigned int width;      // +0x00: number of CRC bits.
    unsigned int mask;       // +0x04: retained bits after each step.
    unsigned int polynomial; // +0x08
    unsigned int initial;    // +0x0c
    unsigned int reflect;    // +0x10: nonzero selects input/output reflection.
    unsigned int finalXor;   // +0x14
    unsigned int value;      // +0x18: running CRC.

    void Reset();
    void operator+=(unsigned char);
    unsigned int u4Reflect(unsigned int, unsigned int);
};

#ifdef GAME_WHOLE_FILE
#include "DwiNew.h"
// The original header had four allocating inlines nine lines apart, so four presets are likely. Only this one is
// called. The function names are inferred.
inline CCRC *NewCRC32() {
    CCRC *crc = new ("source/system/crc.h:241") CCRC;
    crc->width = 32;
    crc->polynomial = 0x04c11db7;
    crc->reflect = 1;
    crc->initial = 0xffffffff;
    crc->finalXor = 0xffffffff;
    crc->mask = 0xffffffff;
    crc->Reset();
    return crc;
}
// Stand-ins: only the labels of the other three survive, in the string pool of every file that includes this header.
inline CCRC *NewUnknownCRC250() { return new ("source/system/crc.h:250") CCRC; }
inline CCRC *NewUnknownCRC259() { return new ("source/system/crc.h:259") CCRC; }
inline CCRC *NewUnknownCRC268() { return new ("source/system/crc.h:268") CCRC; }
#endif

#endif
