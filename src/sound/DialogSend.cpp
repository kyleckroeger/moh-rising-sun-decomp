// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "NPCVocal.h"

int GetSubtitleIndexFromCRC(unsigned int);

// Inferred: the object writes both members through one copy of the record's address.
static inline void SetGate(NPCVocalData &voice, float gate) { voice.gate = gate; }
static inline void SetType(NPCVocalData &voice, int type) { voice.type = type; }

int ScriptDialogSoundAliasEvent::SendEvent() {
    int subtitle = GetSubtitleIndexFromCRC(alias);
    field_10[2] = subtitle;
    int id = SoundAliasEvent::SendEvent();
    if (id && emitter->GetObjRef() && subtitle > -1) {
        s_entries.clear();
        dwi::list<SoundEntry *> &active = s_entries;
        g_SoundMan.GetSchedule().GetSoundEntries(id, active);
        for (dwi::list<SoundEntry *>::iterator it = active.begin(); it != active.end(); it++)
            (*it)->filterEnabled = 1;
        NPCVocalData voice;
        voice.object = (ISceneNode *)emitter->GetObjRef();
        voice.handle = id;
        SetGate(voice, 0.0f);
        SetType(voice, 3);
        g_npcVocalMan.AddOrReplaceVocal(voice, 0);
    }
    return id;
}
