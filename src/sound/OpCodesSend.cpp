// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventDispatch.h"

extern char *s_pszOpcode[];
extern char *s_pszSurface[];
extern int s_iNumSurface, s_iNumOpcode;
static const char movementSurface[] __attribute__((section(".rodata.movement"), aligned(4))) = "Mvmt_%s_%s";
static const char movement[] __attribute__((section(".rodata.movement"), aligned(4))) = "Mvmt_%s";

int OpCodesSoundEvent::SendEvent() {
    s_soundEntries.Clear();
    int zone = g_SoundMan.soundZone;
    if (field_30 >= s_iNumOpcode || field_2c > s_iNumSurface || zone >= 100)
        return 0;
    if (field_2c > 0) {
        sprintf(s_szAliasStr, movementSurface, s_pszOpcode[field_30], s_pszSurface[field_2c - 1]);
        AppendZone(zone);
        LookupAlias();
        if (!s_soundEntries.GetEntries().count && zone > 0) {
            sprintf(s_szAliasStr, movementSurface, s_pszOpcode[field_30], s_pszSurface[field_2c - 1]);
            LookupAlias();
        }
    }
    if (!s_soundEntries.GetEntries().count) {
        sprintf(s_szAliasStr, movement, s_pszOpcode[field_30]);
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
    return g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
}
