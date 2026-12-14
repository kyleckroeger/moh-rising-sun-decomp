// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

#ifdef DECOMP_COMPARE
extern int g_bDisableSound;

void SoundSchedule::CleanListandCallBackObj() {
    if (g_bDisableSound) return;
    typedef dwi::list<SoundEntry *>::iterator Iter;
    Iter it = entries.begin();
    while (it != entries.end()) {
        SoundEntry *entry = *it;
        if (entry->eventID == (unsigned int)-12) entry->field_4c = 1;
        if (!entry->field_4c) {
            it++;
            continue;
        }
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
    }
}
#endif
