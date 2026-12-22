// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "NPCVocal.h"
#include "SoundEntryPool.h"

extern SoundEntryPool s_soundEntries;
extern char s_szAliasStr[256];
unsigned int GetStringCRC(const char *);

int AiVocalsSoundEvent::GetSoundEntries(bool &repeated) {
    int result;
    int tries = 0;
    do {
        s_soundEntries.Clear();
        result = g_SoundMan.GetSoundEntries(s_soundEntries, GetStringCRC(s_szAliasStr));
        dwi::list<SoundEntry *> &entries = s_soundEntries.GetEntries();
        dwi::list<SoundEntry *>::iterator first = entries.begin();
        if (first == entries.end() ||
            !g_npcVocalMan.HasVocalPlayedRecently((*first)->patch, (*first)->bankMask)) {
            repeated = false;
            break;
        }
        ++tries;
    } while (tries < 5);
    if (tries == 5) repeated = true;
    return result;
}
