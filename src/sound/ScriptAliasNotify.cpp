// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "Color.h"

extern int g_bInMultiplayerMode;
int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);
int GetSubtitleIndexFromCRC(unsigned int);
void DisplaySubtitle(int, CColor);

void ScriptSoundAliasEvent::NotifyScriptCallback(SoundEntry *entry, SoundCBEventCode code) {
    if (code & 2) {
        int *args = entry->params;
        BSObject *object = (BSObject *)args[0];
        if (object) {
            int event = args[1];
            if (event != -1) BSObjectTriggerEvent(object, event, 0, 0, false);
        }
    }
    if (code & 1) {
        int subtitle = entry->params[2];
        CColor white(255, 255, 255, 255);
        if (subtitle < 0) subtitle = GetSubtitleIndexFromCRC(entry->subtitleCRC);
        if (subtitle >= 0 && !g_bInMultiplayerMode) DisplaySubtitle(subtitle, white);
    }
}
