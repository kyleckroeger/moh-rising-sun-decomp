// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "Moh3SoundEvents.h"
#include "SoundEntryPool.h"

void DebugMsg(const char *, ...);
extern SoundEntryPool s_soundEntries;

int AmbientStreamSoundEvent::SendEvent() {
    s_soundEntries.Clear();
    s_ActiveAmbiences.clear();
    g_SoundMan.GetSoundEntries(s_soundEntries, selectedTrack);
    if (!s_soundEntries.GetEntries().count)
        return 0;
    if (s_soundEntries.GetEntries().count > 1) {
        DebugMsg("ERROR!!! CAN ONLY HAVE 1 ENTRY PER STREAM ALIAS!!!\n");
        return 0;
    }
    dwi::list<SoundEntry *>::iterator it = s_soundEntries.GetEntries().begin();
    (*it)->SetVolume((*it)->volumeLimit * volume);
    (*it)->field_04 = 0;
    (*it)->spatial = 0;
    unsigned int result = g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
    currentTrack = selectedTrack;
    if (result)
        s_ActiveAmbiences.insert(s_ActiveAmbiences.begin(), result);
    return result;
}
