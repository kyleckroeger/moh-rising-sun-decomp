// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventDispatch.h"

extern char *s_pszGunType[];
extern int s_iNumGunType;
static const char weaponAlias[] __attribute__((section(".rodata.alias"), aligned(4))) = "WpnSlct_%s";

int ChangeWeaponSoundEvent::SendEvent() {
    s_soundEntries.Clear();
    int zone = g_SoundMan.soundZone;
    if (field_3c >= s_iNumGunType || zone >= 100)
        return 0;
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
    }
    return g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
}
