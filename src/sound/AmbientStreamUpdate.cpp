// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventLists.h"
#include "SoundEntryPool.h"

void DebugMsg(const char *, ...);
extern SoundEntryPool s_soundEntries;

static inline void RecordHandle(dwi::list<unsigned int> &handles, const unsigned int &handle) {
    handles.insert(handles.begin(), handle);
}

int AmbientStreamSoundEvent::UpdateEvent(unsigned int handle, int flags) {
    int result = handle;
    s_soundEntries.Clear();
    s_entries.clear();
    if ((flags & 1) && selectedTrack != currentTrack) {
        if (s_ActiveAmbiences.count == 2)
            RemoveOldest(s_ActiveAmbiences);
        dwi::list<SoundEntry *> &active = s_entries;
        g_SoundMan.GetSchedule().GetSoundEntries(handle, active);
        if (s_entries.count > 0) {
            dwi::list<SoundEntry *>::iterator old = s_entries.begin();
            (*old)->SetFade((*old)->volume, 0.0f, true);
        }
        int status = g_SoundMan.GetSoundEntries(s_soundEntries, selectedTrack);
        if (s_soundEntries.GetEntries().count != 1) {
            if (s_soundEntries.GetEntries().count > 1) {
                DebugMsg("SOUND WARNING! %d SOUND ENTRIES EXIST FOR AMBIENT STREAM ALIAS %X. MUST ONLY BE 1. BAILING OUT!\n", s_soundEntries.GetEntries().count, selectedTrack);
            } else {
                if (status == -2)
                    DebugMsg("AmbientStreamSoundEvent: alias (CRC = %x) found but desired bank is not loaded.\n", selectedTrack);
                else if (status == -1)
                    DebugMsg("AmbientStreamSoundEvent: alias (CRC = %x) not found", selectedTrack);
                else if (status == 0)
                    DebugMsg("AmbientStreamSoundEvent: alias (CRC = %x) not played on purpose, Percent Play", selectedTrack);
                DebugMsg("SOUND WARNING! ZERO SOUND ENTRIES EXIST FOR AMBIENT STREAM ALIAS %X. MUST BE 1 AT LEAST 1. BAILING OUT!\n", selectedTrack);
            }
            return 1;
        }
        dwi::list<SoundEntry *>::iterator next = s_soundEntries.GetEntries().begin();
        float target = (*next)->volumeLimit * volume;
        (*next)->SetVolume(0.0f);
        (*next)->SetFade(0.0f, target, false);
        (*next)->field_04 = 0;
        (*next)->spatial = 0;
        result = g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
        currentTrack = selectedTrack;
        // The input handle controls insertion even if scheduling returned zero.
        if (handle)
            RecordHandle(s_ActiveAmbiences, result);
    }
    if (flags & 2) {
        s_entries.clear();
        dwi::list<SoundEntry *> &active = s_entries;
        g_SoundMan.GetSchedule().GetSoundEntries(handle, active);
        for (dwi::list<SoundEntry *>::iterator it = s_entries.begin(); it != s_entries.end(); it++)
            (*it)->SetVolume((*it)->volumeLimit * volume);
    }
    return result;
}
