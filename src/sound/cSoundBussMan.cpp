// The sound buss manager (cSoundBussMan.cpp): the free list of busses, the busses by name, and the active ones and those
// that finished last, which new sounds are fitted to. AI-assisted reconstruction from GR8E69; see docs/Sound.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "SoundManager.h"
#include "SoundBuss.h"
#include "PlacementNew.h"
#include "SoundQueue.h"

void DebugMsg(const char *, ...);

cSoundBuss *g_pFreeBussList = 0;
cSoundBuss g_AllBusses[32];

void cSoundBussMan::InitSoundBussFreeList() {
    g_pFreeBussList = g_AllBusses;
    cSoundBuss *buss = g_AllBusses;
    for (int i = 31; i != 0; i--) {
        buss->next = buss + 1;
        buss++;
    }
    buss->next = 0;
}

void ShutdownSoundBussMan() {
    g_pFreeBussList = 0;
}

cSoundBuss *GetFreeSoundBuss() {
    cSoundBuss *buss = 0;
    if (g_pFreeBussList) {
        buss = g_pFreeBussList;
        g_pFreeBussList = buss->next;
    }
    if (buss)
        buss = new (buss) cSoundBuss;
    return buss;
}

cSoundBussMan::cSoundBussMan() {
    busses = 0;
    bussCount = 0;
}

void cSoundBussMan::Init() {
    inactive.reserve(3);
    active.reserve(3);
    inactive.resize(3);
    active.resize(3);
    busses = 0;
    bussCount = 0;
    activeCount = 0;
    InitSoundBussFreeList();
}

void cSoundBussMan::Shutdown() {
    dwi::ResetList(inactive);
    dwi::ResetList(active);
    busses = 0;
    bussCount = 0;
    ShutdownSoundBussMan();
}

void cSoundBussMan::AddBuss(unsigned int crc, unsigned char *row, ColumnMap *columns, int count) {
    cSoundBuss *buss = FindBuss(crc);
    if (!buss) {
        buss = GetFreeSoundBuss();
        if (!buss) {
            DebugMsg("*************************************************************\n");
            DebugMsg("The Buss Schedule queue is full!\n");
            DebugMsg("the buss you tried to add is being dropped\n");
            DebugMsg("some investigation should be done as to why the queue is full\n");
            DebugMsg("the manager size is currently set to %d", 32);
            DebugMsg("*************************************************************\n");
            return;
        }
        buss->next = busses;
        busses = buss;
        buss->crc = crc;
        ++bussCount;
    }
    buss->SetSoundBuss(crc, row, columns, count);
}

void cSoundBussMan::Update(float dt) {
    dwi::list<cSoundBuss *>::iterator it(0);
    for (it = active.begin(); it != active.end(); it++) {
        cSoundBuss *buss = *it;
        if (buss) {
            short isActive = buss->active;
            if (isActive) {
                buss->IncrementClock(dt);
            } else {
                AddInactiveRetroFit(buss);
                *it = (cSoundBuss *)isActive;
                activeCount--;
            }
        }
    }
}

cSoundBuss *cSoundBussMan::FindBuss(unsigned int crc) {
    for (cSoundBuss *buss = busses; buss; buss = buss->next) {
        if (buss->crc == crc)
            return buss;
    }
    return 0;
}

int cSoundBussMan::ActivateBuss(unsigned int crc) {
    cSoundBuss *buss = FindBuss(crc);
    if (buss) {
        dwi::list<cSoundBuss *>::iterator last = inactive.end();
        last--;
        if (*last != buss) {
            buss->ActivateBuss();
            AddActiveBusses(buss);
        }
    }
    return 1;
}

void cSoundBussMan::RetroFitNewSound(SoundEntry *entry) {
    ApplyInactiveBusses(entry);
    dwi::list<cSoundBuss *>::iterator it(0);
    for (it = active.begin(); it != active.end(); it++) {
        if (*it)
            (*it)->RetroFit(entry);
    }
}

void cSoundBussMan::AddInactiveRetroFit(cSoundBuss *buss) {
    RemoveOldestBussIfFull(inactive);
    inactive.push_back(buss);
}

void cSoundBussMan::ApplyInactiveBusses(SoundEntry *entry) {
    dwi::list<cSoundBuss *>::iterator it(0);
    const unsigned int *crcs = entry->bussCRCs;
    for (it = inactive.begin(); it != inactive.end(); it++) {
        cSoundBuss *buss = *it;
        if (!buss) continue;
        const unsigned int *wanted = crcs;
        int i = 0;
        do {
            if (buss->crc == *wanted) {
                entry->SetVolume(entry->volumeLimit * (*it)->volume);
                break;
            }
            wanted++;
        } while (++i < 8);
    }
}

void cSoundBussMan::AddActiveBusses(cSoundBuss *buss) {
    if (++activeCount > 3) {
        dwi::list<cSoundBuss *>::iterator it(0);
        it = active.begin();
        (*it)->DeactivateBuss();
        AddInactiveRetroFit(*it);
        activeCount--;
    }
    RemoveOldestBussIfFull(active);
    active.push_back(buss);
}

void cSoundBussMan::ApplyActiveBusses(SoundEntry *entry) {
    dwi::list<cSoundBuss *>::iterator it(0);
    for (it = active.begin(); it != active.end(); it++) {
        if (*it)
            (*it)->UpdateBussEntry(entry);
    }
}
