// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#ifndef GAME_SOUND_EVENT_DISPATCH_H
#define GAME_SOUND_EVENT_DISPATCH_H
#include "Moh3SoundEvents.h"
#include "SoundEntryPool.h"
#include "StringCRC.h"

extern "C" int sprintf(char *, const char *, ...);
extern "C" char *strcat(char *, const char *);
extern SoundEntryPool s_soundEntries;
extern char s_szAliasStr[256];

static inline void RemoveOldest(dwi::list<unsigned int> &handles) {
    g_SoundMan.GetSchedule().RemoveSound(handles.head.prev->data);
    handles.erase(handles.head.prev);
}

static inline void AppendZone(int zone) {
    if (zone > 0) {
        char suffix[16];
        sprintf(suffix, "_Zone%d", zone);
        strcat(s_szAliasStr, suffix);
    }
}

static inline void LookupAlias() {
    g_SoundMan.GetSoundEntries(s_soundEntries, GetStringCRC(s_szAliasStr));
}
#endif
