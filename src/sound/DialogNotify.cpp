// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "NPCVocal.h"

void ScriptDialogSoundAliasEvent::NotifyScriptCallback(SoundEntry *entry, SoundCBEventCode code) {
    if (code & 2) g_npcVocalMan.RemoveVocal(entry->eventID, 0);
    ScriptSoundAliasEvent::NotifyScriptCallback(entry, code);
}
