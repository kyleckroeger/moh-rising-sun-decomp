// The sounds that are playing (soundschedule.cpp): the list, its busses, and the update that starts, changes and ends them.
// AI-assisted reconstruction from GR8E69. See docs/Sound.md and docs/research/audio-scheduling.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "SoundEntryLists.h"
#include "DwiList.h"
#include "SoundManager.h"
#include "SoundEntryPool.h"

SoundSchedule::SoundSchedule() : nextEventID(99) {}

void SoundSchedule::Init() {
    banks.reserve(150);
    streams.reserve(10);
    entries.reserve(160);
}

void SoundSchedule::Shutdown() {
    dwi::list<SoundEntry *>::iterator it(0);
    // The original walks the pointer list without calling the entries.
    for (it = entries.begin(); it != entries.end(); it++) {}
    dwi::ResetList(banks);
    dwi::ResetList(streams);
    dwi::ResetList(entries);
    busses.Shutdown();
}

extern int g_bDisableSound;

unsigned int SoundSchedule::AddSounds(const SoundEntryPool &pool) {
    unsigned int id = 0;
    if (g_bDisableSound) return 0;
    const dwi::list<SoundEntry *> &entries = pool.GetEntries();
    if (entries.count) id = AllocateEventID();
    for (dwi::list<SoundEntry *>::iterator it = entries.begin(); it != entries.end(); it++) {
        busses.RetroFitNewSound(*it);
        (*it)->eventID = id;
        if ((*it)->spatial) (*it)->Calculate3D();
        if (Add(*it) < 0) return 0;
    }
    return id;
}

int SoundSchedule::GetAllStreams(dwi::list<SoundEntryStream *> &out) {
    dwi::list<SoundEntryStream>::iterator it(0);
    int count = 0;
    if (g_bDisableSound) return 0;
    for (it = streams.begin(); it != streams.end(); it++) {
        out.push_back(&*it);
        ++count;
    }
    return count;
}

int SoundSchedule::GetAllBankSounds(dwi::list<SoundEntryBank *> &out) {
    dwi::list<SoundEntryBank>::iterator it(0);
    int count = 0;
    if (g_bDisableSound) return 0;
    for (it = banks.begin(); it != banks.end(); it++) {
        out.push_back(&*it);
        ++count;
    }
    return count;
}

void SoundSchedule::RemoveSound(unsigned int id) {
    if (g_bDisableSound) return;
    dwi::list<SoundEntry *>::iterator it = entries.begin();
    while (it != entries.end()) {
        if ((*it)->eventID == id) {
            (*it)->Stop();
            it = Remove(it);
        } else it++;
    }
}

void SoundSchedule::GetSoundEntries(unsigned int id, dwi::list<SoundEntry *> &out) {
    out.clear();
    if (g_bDisableSound) return;
    for (dwi::list<SoundEntry *>::iterator it = entries.begin(); it != entries.end(); it++) {
        if ((*it)->eventID == id) out.push_back(*it);
    }
}

void SoundSchedule::Update(float elapsed) {
    if (g_bDisableSound) return;
    dwi::list<SoundEntry *>::iterator it(0);
    busses.Update(elapsed);
    for (it = entries.begin(); it != entries.end(); ) {
        SoundEntry *entry = *it++;
        if (entry->spatial) entry->Calculate3D();
        if (!(entry->delay > 0.0f)) busses.ApplyActiveBusses(entry);
        if (entry->WantsCallback(8)) {
            entry->callbackDelta = elapsed;
            entry->DoNotifyCallback((SoundCBEventCode)8);
        }
    }
    CommitSNDSounds(elapsed);
    CleanListandCallBackObj();
}

void SoundSchedule::CommitSNDSounds(float elapsed) {
    typedef dwi::list<SoundEntry *>::iterator Iter;
    Iter it(0);
    if (g_bDisableSound) return;
    for (it = entries.begin(); it != entries.end(); ) {
        SoundEntry *entry = *it++;
        if (!(entry->delay <= 0.0f)) {
            if (!g_SoundMan.paused) entry->delay -= elapsed;
            continue;
        }
        if (entry->handle < 0) {
            if (entry->WantsCallback(1)) {
                bool notify = true;
                for (Iter other = entries.begin(); other != entries.end(); other++) {
                    if ((*other)->eventID == entry->eventID && (*other)->handle >= 0 &&
                        (*other)->WantsCallback(1)) {
                        notify = false;
                        break;
                    }
                }
                if (notify) entry->DoNotifyCallback((SoundCBEventCode)1);
            }
            if (entry->Play() < 0) entry->field_4c = 1;
            else if (entry->updates) entry->UpDateSoundParams();
        } else {
            if (entry->updates) entry->UpDateSoundParams();
            if (entry->CheckFade()) entry->field_4c = 1;
            if (!entry->looping && entry->IsFinished()) entry->field_4c = 1;
        }
    }
}

void SoundSchedule::CleanListandCallBackObj() {
    typedef dwi::list<SoundEntry *>::iterator Iter;
    Iter it(0);
    if (g_bDisableSound) return;
    for (it = entries.begin(); it != entries.end();) {
        SoundEntry *entry = *it;
        if (entry->eventID == (unsigned int)-12) entry->field_4c = 1;
        if (entry->field_4c) {
            if (entry->WantsCallback(2)) {
                bool notify = true;
                for (Iter other = entries.begin(); other != entries.end(); other++) {
                    if ((*other)->eventID == entry->eventID && !(*other)->field_4c &&
                        (*other)->WantsCallback(2)) {
                        notify = false;
                        break;
                    }
                }
                if (notify) entry->DoNotifyCallback((SoundCBEventCode)2);
            }
            (*it)->Stop();
            it = Remove(it);
        } else {
            it++;
        }
    }
}

void SoundSchedule::ActivateBuss(unsigned int crc) {
    if (!g_bDisableSound) busses.ActivateBuss(crc);
}

void SoundSchedule::InitBuss() {
    if (!g_bDisableSound) busses.Init();
}

void SoundSchedule::AddBuss(unsigned int crc, unsigned char *row, ColumnMap *columns, int count) {
    if (!g_bDisableSound) busses.AddBuss(crc, row, columns, count);
}

int SoundSchedule::Add(SoundEntry *entry) {
    SoundEntry *copy = 0;
    if (g_bDisableSound) return 0;
    if (entry->GetTypeID() == 0) {
        if (banks.size() >= 150) return -4;
        banks.push_back(*(SoundEntryBank *)entry);
        copy = &banks.back();
    } else {
        if (streams.size() >= 10) return -4;
        streams.push_back(*(SoundEntryStream *)entry);
        copy = &streams.back();
    }
    entries.push_back(copy);
    return 0;
}

dwi::list_iter<SoundEntry *> SoundSchedule::Remove(dwi::list_iter<SoundEntry *> pos) {
    SoundEntry *entry = *pos;
    if (entry->GetTypeID() == 0) {
        for (dwi::list<SoundEntryBank>::iterator it = banks.begin(); it != banks.end(); it++) {
            if (*pos == &*it) {
                banks.erase(it);
                break;
            }
        }
    } else if (entry->GetTypeID() == 1) {
        for (dwi::list<SoundEntryStream>::iterator it = streams.begin(); it != streams.end(); it++) {
            if (*pos == &*it) {
                streams.erase(it);
                break;
            }
        }
    }
    return entries.erase(pos);
}
