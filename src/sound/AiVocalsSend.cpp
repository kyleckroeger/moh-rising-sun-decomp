// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "Moh3SoundEvents.h"
#include "SoundEntryPool.h"
#include "NPCVocal.h"

extern "C" int sprintf(char *, const char *, ...);
extern "C" char *strcat(char *, const char *);
extern SoundEntryPool s_soundEntries;
extern char s_szAliasStr[256];

extern int s_iNumAIState, s_iNumVoiceType;
extern char *s_pszAIState[], *s_pszVoiceType[];
static const char vocalAlias[] __attribute__((section(".rodata.vocal"), aligned(4))) = "%s_%s";
static const char zoneSuffix[] __attribute__((section(".rodata.zone"), aligned(4))) = "_Zone%d";

static inline void SetGate(NPCVocalData &voice, float gate) { voice.gate = gate; }
static inline void SetRemaining(RecentSoundRecord &recent, float gate) { recent.remaining = gate; }

int AiVocalsSoundEvent::SendEvent() {
    s_soundEntries.Clear();
    int zone = g_SoundMan.soundZone;
    if (field_3c >= s_iNumAIState || field_40 >= s_iNumVoiceType || zone > 99)
        return 0;
    int type = 1;
    if (field_3c == 0)
        type = 2;
    else if (field_3c == 1)
        type = 4;
    int playing = g_npcVocalMan.GetVocalTypePlaying(emitter->GetObjRef());
    if ((type == 1 && playing) || (type == 2 && playing == 3))
        return 0;
    sprintf(s_szAliasStr, vocalAlias, s_pszVoiceType[field_40], s_pszAIState[field_3c]);
    if (zone > 0) {
        char suffix[16];
        sprintf(suffix, zoneSuffix, zone);
        strcat(s_szAliasStr, suffix);
    }
    bool skip = false;
    GetSoundEntries(skip);
    if (!s_soundEntries.GetEntries().count) {
        if (zone > 0) {
            sprintf(s_szAliasStr, vocalAlias, s_pszVoiceType[field_40], s_pszAIState[field_3c]);
            GetSoundEntries(skip);
        }
        if (!s_soundEntries.GetEntries().count)
            return 0;
    }
    if (skip)
        return 0;
    dwi::list<SoundEntry *> &entries = s_soundEntries.GetEntries();
    for (dwi::list<SoundEntry *>::iterator it = entries.begin(); it != entries.end(); it++) {
        (*it)->SetAzimuth(field_24);
        (*it)->SetDistance(field_28);
        (*it)->SetCallback((int)NotifyCallback, 2);
        (*it)->SetEmitter(emitter);
    }
    SoundEntryPool &pool = s_soundEntries;
    unsigned int handle = g_SoundMan.GetSchedule().AddSounds(pool);
    if (handle) {
        dwi::list<SoundEntry *>::iterator first = s_soundEntries.GetEntries().begin();
        NPCVocalData voice;
        RecentSoundRecord recent;
        voice.object = (ISceneNode *)emitter->GetObjRef();
        voice.type = type;
        voice.handle = handle;
        // State 13 uses the shorter recent-playback interval as well.
        if (type == 1) {
            SetGate(voice, 299.69998f);
            if (field_3c == 13)
                SetRemaining(recent, 299.69998f);
            else
                SetRemaining(recent, 1798.19995f);
        } else {
            SetGate(voice, 0.0f);
            SetRemaining(recent, 299.69998f);
        }
        recent.patch = (*first)->patch;
        recent.bankMask = (*first)->bankMask;
        g_npcVocalMan.AddOrReplaceVocal(voice, &recent);
    }
    return handle;
}
