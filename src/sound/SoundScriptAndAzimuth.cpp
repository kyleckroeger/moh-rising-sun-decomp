// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "CVector3.h"
#include "SoundPlaybackInit.h"
class CPlayerObject;
extern int g_bDisableSound;

unsigned int GetStringCRC(const char *);

static inline void SetAlias(SoundAliasEvent &event, const char *name) { event.alias = GetStringCRC(name); }

int PlayScriptedSoundFromCode(char *name) {
    if (g_bDisableSound)
        return -12;
    SoundAliasEvent event;
    SetAlias(event, name);
    return event.SendEvent();
}

void GetAzimuthAndDistance(const CVector3 &, const CPlayerObject *, unsigned short *, unsigned short *);

unsigned short GetAzimuth(const CVector3 &position, const CPlayerObject *player) {
    if (g_bDisableSound)
        return 0;
    unsigned short azimuth = 0;
    GetAzimuthAndDistance(position, player, &azimuth, 0);
    return azimuth;
}
