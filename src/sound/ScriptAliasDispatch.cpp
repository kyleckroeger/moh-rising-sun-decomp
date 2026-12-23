// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

extern int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);

void ScriptSoundAliasEvent::DoScriptCallback(unsigned int id) {
    s_entries.clear();
    dwi::list<SoundEntry *> &active = s_entries;
    g_SoundMan.GetSchedule().GetSoundEntries(id, active);
    if (active.begin() != active.end()) {
        const int *params = (*active.begin())->params;
        if (params[0]) {
            int event = params[1];
            if (event != -1) BSObjectTriggerEvent((BSObject *)params[0], event, 0, 0, false);
        }
    }
}
