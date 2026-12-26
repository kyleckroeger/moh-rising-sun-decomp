// CGameSettings: the profile checksum. A part of GameSettings.cpp, which says why the file is split.
#include "GameSettingsViews.h"
#include "CRC.h"
extern "C" void *DWI_alloc(const char *, int, int);
inline void *operator new(unsigned int, void *p) { return p; }

int CGameSettings::GetProfilesCRCValue() {
    CCRC *crc = new (DWI_alloc("source/system/crc.h:241", sizeof(CCRC), 1024)) CCRC;
    crc->width = 32;
    crc->polynomial = 0x04c11db7;
    crc->reflect = 1;
    crc->initial = 0xffffffff;
    crc->finalXor = 0xffffffff;
    crc->mask = 0xffffffff;
    crc->Reset();
    unsigned char *bytes = (unsigned char *)profile->profiles;
    for (int i = 0x31660; i != 0; i--) *crc += *bytes++;
    unsigned int result;
    if (crc->reflect) result = crc->finalXor ^ crc->u4Reflect(crc->value, crc->width);
    else result = crc->finalXor ^ crc->value;
    delete crc;
    return result;
}
