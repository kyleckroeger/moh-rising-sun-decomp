// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#ifdef DECOMP_COMPARE
extern int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);

void ScriptSoundAliasEvent::DoScriptCallback(unsigned int id) {
    s_entries.clear();
    g_SoundMan.GetSchedule().GetSoundEntries(id, s_entries);
    if (s_entries.begin() != s_entries.end()) {
        SoundEntry *entry = *s_entries.begin();
        if (entry->params[0] && entry->params[1] != -1)
            BSObjectTriggerEvent((BSObject *)entry->params[0], entry->params[1], 0, 0, false);
    }
}
#endif
