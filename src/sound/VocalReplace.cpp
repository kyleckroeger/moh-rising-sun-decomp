// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "NPCVocal.h"
#include "SoundQueue.h"

#ifdef DECOMP_COMPARE
void NPCVocalMan::AddOrReplaceVocal(const NPCVocalData &voice, RecentSoundRecord *record) {
    for (Iterator it = playing.begin(); it != playing.end(); it++) {
        if ((*it).object.Get() == voice.object.Get()) {
            if ((*it).type == 3) ScriptSoundAliasEvent::DoScriptCallback((*it).handle);
            g_SoundMan.GetSchedule().RemoveSound((*it).handle);
            EraseSoundCopy(playing, it);
            break;
        }
    }
    if (record) {
        int mask = record->bankMask;
        ResolveBankMask(mask);
        record->bankMask = mask;
        recent.push_back(*record);
    }
    AppendSoundCopy(playing, voice);
}
#endif
