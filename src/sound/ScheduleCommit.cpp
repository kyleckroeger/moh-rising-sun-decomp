// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

#ifdef DECOMP_COMPARE
extern int g_bDisableSound;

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
#endif
