// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "NPCVocal.h"

#include "SoundManager.h"

void ResolveBankMask(int &mask) {
    if (!(mask & 0x40000000)) {
        int bank = 1;
        while (bank < 30 && !g_SoundMan.GetBankManager().GetAsyncIsLoaded((EUberBankTypes)bank))
            ++bank;
        mask &= 1 << (bank - 1);
    } else mask &= 0x40000000;
}
