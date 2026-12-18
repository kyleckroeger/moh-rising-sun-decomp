// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "Moh3SoundEvents.h"
#include "SoundEntryPool.h"
#include "StringCRC.h"

extern "C" int sprintf(char *, const char *, ...);
extern SoundEntryPool s_soundEntries;

extern char *s_pszVehicle[];
extern char *s_pszVehicleDoppler[];
float GetStaticObjSpeedRelativeToPlayer(CStaticObject *);
static const float speedScale[] __attribute__((section(".rodata.doppler"), aligned(4))) = {67.0f};
static const float minSpeed[] __attribute__((section(".rodata.doppler"), aligned(4))) = {10.0f};
static const float secondBand[] __attribute__((section(".rodata.doppler"), aligned(4))) = {20.0f};
static const float thirdBand[] __attribute__((section(".rodata.doppler"), aligned(4))) = {48.0f};
static const float fourthBand[] __attribute__((section(".rodata.doppler"), aligned(4))) = {81.0f};

void VehicleMvmtSoundEvent::PlayOneshotSound() {
    CStaticObject *object = source.node->AsStaticObject();
    if (field_64)
        return;
    float relative = GetStaticObjSpeedRelativeToPlayer(object) * speedScale[0];
    const char *band = 0;
    if (!(relative >= minSpeed[0])) {
        oneShot = 0;
        state = 2;
        UpdateVehicleSound(3);
        return;
    }
    if (!(relative >= secondBand[0]))
        band = s_pszVehicleDoppler[0];
    else if (!(relative >= thirdBand[0]))
        band = s_pszVehicleDoppler[1];
    else if (!(relative >= fourthBand[0]))
        band = s_pszVehicleDoppler[2];
    else
        band = s_pszVehicleDoppler[3];
    char alias[256];
    sprintf(alias, "%s_%s", s_pszVehicle[vehicle], band);
    s_soundEntries.Clear();
    g_SoundMan.GetSoundEntries(s_soundEntries, GetStringCRC(alias));
    if (!s_soundEntries.GetEntries().count)
        return;
    for (dwi::list<SoundEntry *>::iterator it = s_soundEntries.GetEntries().begin();
         it != s_soundEntries.GetEntries().end(); it++) {
        (*it)->SetCallback((int)NotifyCallback, 2);
        (*it)->SetEmitter(&source);
    }
    handle = g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
    if (handle)
        field_64 = 1;
}
