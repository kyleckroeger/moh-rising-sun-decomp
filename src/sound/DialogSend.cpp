// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "NPCVocal.h"

#ifdef DECOMP_COMPARE
int GetSubtitleIndexFromCRC(unsigned int);

int ScriptDialogSoundAliasEvent::SendEvent() {
    int subtitle = GetSubtitleIndexFromCRC(alias);
    field_10[2] = subtitle;
    int id = SoundAliasEvent::SendEvent();
    if (id && emitter->GetObjRef() && subtitle >= 0) {
        s_entries.clear();
        g_SoundMan.GetSchedule().GetSoundEntries(id, s_entries);
        for (dwi::list<SoundEntry *>::iterator it = s_entries.begin(); it != s_entries.end(); it++)
            (*it)->filterEnabled = 1;
        NPCVocalData voice;
        voice.object = (ISceneNode *)emitter->GetObjRef();
        voice.handle = id;
        voice.gate = 0.0f;
        voice.type = 3;
        g_npcVocalMan.AddOrReplaceVocal(voice, 0);
    }
    return id;
}
#endif
