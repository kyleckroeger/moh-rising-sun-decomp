// The loaded sound banks (BankMan.cpp): a table of 33 slots with bank handles. The names of the members are inferred.
// AI-assisted reconstruction from GR8E69; see docs/Sound.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "SoundManager.h"
#include "SND.h"
#include <string.h>

extern "C" void *DWI_alloc(const char *, int, int);

BankMan::BankMan() {
    count = 0;
    asyncBank = -1;
    asyncLoading = 0;
    memset(headers, 0, sizeof(headers));
    for (int i = 0; i < 33; i++) {
        banks[i] = -12;
        headers[i] = 0;
    }
}

int BankMan::AddSoundBank(unsigned char *data) {
    int bank;
    SNDbankadd(&bank, data);
    void *header = DWI_alloc("source/sound/BankMan.cpp:46", SNDbankheadersize(bank), 1024);
    if (!header)
        return -1;
    SNDbankheadercopy(header, bank);
    int slot = 31;
    banks[slot] = bank;
    headers[slot] = header;
    count++;
    return bank;
}

void BankMan::RemoveSoundBanks() {
    for (int i = 0; i < 33; i++) {
        if (banks[i] != -12)
            RemoveSoundBank(banks[i]);
    }
}

void BankMan::RemoveSoundBank(int bank) {
    for (int i = 0; i <= 32; i++) {
        if (banks[i] == bank) {
            SNDbankremove(banks[i]);
            banks[i] = -12;
            if (headers[i]) {
                delete[] (char *)headers[i];
                headers[i] = 0;
            }
            count--;
            return;
        }
    }
}

int BankMan::GetBankHandle(SoundEntryBank &entry) {
    unsigned int mask = entry.bankMask;
    for (int i = 1; i <= 32; i++) {
        if ((unsigned int)(i - 31) <= 1 || asyncLoading != 1) {
            if (mask & (1 << (i - 1))) {
                if (banks[i] != -12)
                    return banks[i];
                entry.field_dc++;
            }
        }
    }
    return -12;
}

int BankMan::GetAsyncLoadStatus() {
    if (!asyncLoading)
        return 0;
    int status = SNDBANK_asyncdone();
    if (status == 0)
        return 1;
    if (status > 0) {
        asyncLoading = 0;
        return 2;
    }
    asyncLoading = 0;
    return -1;
}

int BankMan::LoadAsyncSoundBank(int slot, char *name, void *buffer, int size, void *(*alloc)(int)) {
    if (asyncLoading == 1)
        return -1;
    if (slot > 30)
        return -1;
    int bank = SNDBANK_asyncload(name, 0, buffer, size, alloc);
    if (bank >= 0) {
        banks[slot] = bank;
        asyncBank = slot;
        asyncLoading = 1;
        count++;
    }
    return bank;
}

int BankMan::GetAsyncIsLoaded(EUberBankTypes type) {
    if ((unsigned int)type <= 32)
        return banks[type] != -12;
    return 0;
}

int BankMan::LoadAsyncSoundBank(int slot, char *data, void *(*alloc)(int)) {
    if (slot > 30)
        return -1;
    int bank;
    SNDbankadd(&bank, data);
    if (bank >= 0) {
        banks[slot] = bank;
        count++;
        void *header = alloc(SNDbankheadersize(bank));
        if (!header)
            return -1;
        SNDbankheadercopy(header, bank);
    }
    return bank;
}
