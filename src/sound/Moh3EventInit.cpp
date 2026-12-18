// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventLists.h"
#include "SoundEntryPool.h"

extern SoundEntryPool s_soundEntries;
extern VehicleMvmtSoundMan s_vehSoundMan;

static inline void ResetVoices(NPCVocalMan &manager) {
    manager.playing.clear();
    manager.recent.clear();
}

static inline void ResetVehicles(VehicleMvmtSoundMan &manager) {
    manager.sounds.clear();
    manager.nextID = 1;
}

void Moh3SoundEvent::InitStaticData() {
    s_soundEntries.Clear();
    ResetVoices(g_npcVocalMan);
    ResetVehicles(s_vehSoundMan);
    ScriptSoundAliasEvent::InitStaticData();
    ScriptDialogSoundAliasEvent::InitStaticData();
    GunshotSoundEvent::InitStaticData();
    ProjImpactSoundEvent::InitStaticData();
    WhizBySoundEvent::InitStaticData();
    VehicleMvmtSoundEvent::InitStaticData();
    AmbientStreamSoundEvent::InitStaticData();
    s_paused = 0;
    g_npcVocalMan.paused = 0;
}
