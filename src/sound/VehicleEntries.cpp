// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventDispatch.h"

extern char *s_pszVehicle[];
extern char *s_pszVehicleStates[];
static const char vehicleAlias[] __attribute__((section(".rodata.vehicle"), aligned(4))) = "Veh_%s_%s";

void VehicleMvmtSoundEvent::GetSoundEntries(SoundEntryPool &pool) const {
    char alias[256];
    int zone = g_SoundMan.soundZone;
    sprintf(alias, vehicleAlias, s_pszVehicle[vehicle], s_pszVehicleStates[state]);
    if (zone > 0) {
        char suffix[16];
        sprintf(suffix, "_Zone%d", zone);
        strcat(alias, suffix);
    }
    g_SoundMan.GetSoundEntries(pool, GetStringCRC(alias));
    if (!pool.GetEntries().count && zone > 0) {
        sprintf(alias, vehicleAlias, s_pszVehicle[vehicle], s_pszVehicleStates[state]);
        g_SoundMan.GetSoundEntries(pool, GetStringCRC(alias));
    }
}
