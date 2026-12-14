// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "NPCVocal.h"
#include "SoundEntryPool.h"

#ifdef DECOMP_COMPARE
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
        if (entries.begin() == entries.end() ||
            !g_npcVocalMan.HasVocalPlayedRecently((*entries.begin())->patch, (*entries.begin())->bankMask)) {
            repeated = false;
            break;
        }
        ++tries;
    } while (tries < 5);
    if (tries == 5) repeated = true;
    return result;
}
#endif
