// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventDispatch.h"

extern char *s_pszGunType[];
extern int s_iNumGunType;
static const char weaponAlias[] __attribute__((section(".rodata.alias"), aligned(4))) = "WpnFire_%s";

int GunshotSoundEvent::SendEvent() {
    s_soundEntries.Clear();
    int zone = g_SoundMan.soundZone;
    if (field_3c >= s_iNumGunType || zone >= 100)
        return 0;
    if (!field_38) {
        if (s_npcActiveGunshots.count == 6) {
            RemoveOldest(s_npcActiveGunshots);
        }
    } else {
        if (s_playerActiveGunshots.count == 6) {
            RemoveOldest(s_playerActiveGunshots);
        }
    }
    sprintf(s_szAliasStr, weaponAlias, s_pszGunType[field_3c]);
    AppendZone(zone);
    LookupAlias();
    if (!s_soundEntries.GetEntries().count) {
        if (zone > 0) {
            sprintf(s_szAliasStr, weaponAlias, s_pszGunType[field_3c]);
            LookupAlias();
        }
        if (!s_soundEntries.GetEntries().count)
            return 0;
    }
    dwi::list<SoundEntry *> &entries = s_soundEntries.GetEntries();
    for (dwi::list<SoundEntry *>::iterator it = entries.begin(); it != entries.end(); it++) {
        (*it)->SetAzimuth(field_24);
        (*it)->SetDistance(field_28);
        (*it)->SetEmitter(emitter);
        (*it)->SetCallback((int)NotifyCallback, 2);
    }
    unsigned int handle = g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
    if (handle) {
        if (!field_38)
            s_npcActiveGunshots.insert(s_npcActiveGunshots.begin(), handle);
        else
            s_playerActiveGunshots.insert(s_playerActiveGunshots.begin(), handle);
    }
    return handle;
}
