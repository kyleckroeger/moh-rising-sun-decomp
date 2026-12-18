// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventDispatch.h"

extern char *s_pszProjectile[];
extern char *s_pszSurface[];
extern int s_iNumSurface, s_iNumProjectile;
static const char projectileSurface[] __attribute__((section(".rodata.projectile"), aligned(4))) = "ProjType_%s_%s";
static const char projectile[] __attribute__((section(".rodata.projectile"), aligned(4))) = "ProjType_%s";

int ProjImpactSoundEvent::SendEvent() {
    if (s_paused)
        return 0;
    s_soundEntries.Clear();
    int zone = g_SoundMan.soundZone;
    if (field_3c <= 0 || field_3c > s_iNumProjectile || field_2c > s_iNumSurface)
        return 0;
    if (s_activeProjImpacts.count == 3) {
        RemoveOldest(s_activeProjImpacts);
    }
    if (field_2c > 0) {
        sprintf(s_szAliasStr, projectileSurface, s_pszProjectile[field_3c - 1], s_pszSurface[field_2c - 1]);
        AppendZone(zone);
        LookupAlias();
        if (!s_soundEntries.GetEntries().count && zone > 0) {
            sprintf(s_szAliasStr, projectileSurface, s_pszProjectile[field_3c - 1], s_pszSurface[field_2c - 1]);
            LookupAlias();
        }
    }
    if (!s_soundEntries.GetEntries().count) {
        sprintf(s_szAliasStr, projectile, s_pszProjectile[field_3c - 1]);
        LookupAlias();
        if (!s_soundEntries.GetEntries().count)
            return 0;
    }
    dwi::list<SoundEntry *> &entries = s_soundEntries.GetEntries();
    for (dwi::list<SoundEntry *>::iterator it = entries.begin(); it != entries.end(); it++) {
        (*it)->SetAzimuth(field_24);
        (*it)->SetDistance(field_28);
        (*it)->SetEmitter(emitter);
    }
    unsigned int handle = g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
    if (handle)
        s_activeProjImpacts.insert(s_activeProjImpacts.begin(), handle);
    return handle;
}
