// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

#ifdef DECOMP_COMPARE
extern int g_bDisableSound;

void SoundSchedule::Update(float elapsed) {
    if (g_bDisableSound) return;
    dwi::list<SoundEntry *>::iterator it(0);
    busses.Update(elapsed);
    for (it = entries.begin(); it != entries.end(); ) {
        SoundEntry *entry = *it++;
        if (entry->spatial) entry->Calculate3D();
        if (entry->delay <= 0.0f) busses.ApplyActiveBusses(entry);
        if (entry->WantsCallback(8)) {
            entry->callbackDelta = elapsed;
            entry->DoNotifyCallback((SoundCBEventCode)8);
        }
    }
    CommitSNDSounds(elapsed);
    CleanListandCallBackObj();
}
#endif
