// AI-assisted GR8E69 reconstruction; see docs/research/save-flow.md.
#include "MemoryCardFlow.h"

struct SaveTrailer { unsigned int crc, version; };
static void GenerateScratchpadCRC() {
    CCRC *crc = new ("source/system/crc.h:241") CCRC;
    crc->width = 32;
    crc->polynomial = 0x04c11db7;
    crc->reflect = 1;
    crc->initial = 0xffffffff;
    crc->finalXor = 0xffffffff;
    crc->mask = 0xffffffff;
    crc->Reset();
    unsigned int count = g_uGameDataSize;
    unsigned char *bytes = g_pScratchpad;
    for (; count; --count)
        *crc += *bytes++;
    unsigned int *trailer = (unsigned int *)(g_pScratchpad + g_uGameDataSize);
    unsigned int value;
    if (crc->reflect)
        value = crc->finalXor ^ crc->u4Reflect(crc->value, crc->width);
    else
        value = crc->finalXor ^ crc->value;
    ((SaveTrailer *)trailer)->crc = value;
    ((SaveTrailer *)trailer)->version = (unsigned int)SPlayerProfile::VERSION;
    delete crc;
}
