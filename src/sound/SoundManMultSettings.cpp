// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundManager.h"

inline SoundEntryBank::~SoundEntryBank() {}

static inline void SetBankMask(SoundEntry &bank, int mask) { bank.bankMask = mask; }

char cSoundMan::GetMultSettings(unsigned char *row, int &stream, int &weight, int &percent) {
    unsigned char group = 0;
    weight = 0;
    int byteValue = 0, wordValue = 0;
    short found = 0;
    int mask = 0;
    for (int i = 0; i < columnCount; i++) {
        unsigned char *field = row + columns[i].offset;
        switch ((unsigned int)columns[i].type) {
        case 0:
        case 1: byteValue = *(signed char *)field; break;
        case 4: wordValue = *(int *)field; break;
        }
        switch (columns[i].nameCRC) {
        case 0xc016bada:
            group = byteValue;
            found++;
            break;
        case 0xa9b0ac1e:
            weight = byteValue;
            found++;
            break;
        case 0x32b69800:
            percent = byteValue;
            if (percent <= 0)
                percent = 100;
            found++;
            break;
        case 0x7fff5f24:
            mask = wordValue;
            found++;
            break;
        }
        if (found == 4)
            break;
    }
    if (!(mask & 0x80000000)) {
        SoundEntryBank bank;
        SetBankMask(bank, mask);
        if (bankMan.GetBankHandle(bank) == -12)
            weight = -1;
        stream = 0;
    } else {
        stream = 1;
    }
    return group;
}
