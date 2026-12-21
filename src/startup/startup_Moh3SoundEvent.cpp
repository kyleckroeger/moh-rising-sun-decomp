// AI-assisted GR8E69 reconstruction. See docs/Startup.md and docs/Sound.md.
#include "SoundEventLists.h"
#include "SoundParameterInit.h"
#include "SoundEntryPool.h"
#include "StaticInitialization.h"
#include "StartupStorage.h"

extern VehicleMvmtSoundMan s_vehSoundMan;
extern SoundEntryPool s_soundEntries;
extern SoundEntryPool s_soundEntries2;
extern dwi::list<WhizBySoundEvent> s_activeWhizBys;
extern dwi::list<SoundEntry *> oldAmbiences __asm__("_23AmbientStreamSoundEvent.s_oldSoundEntries");
struct VocalEntry {
    int first, second;
    VocalEntry() : first(0), second(0) {}
};
extern VocalEntry vocalData[32] __asm__("_18AiVocalsSoundEvent.s_dataTable");

inline SceneNodeSoundEmitter::SceneNodeSoundEmitter() {}
inline VehicleMvmtSoundEvent::VehicleMvmtSoundEvent()
    : state(1), vehicle(0), mode(2), oneShot(0), field_4c(0), basePitch(4096),
      speed(field_0c), id(0), handle(0), field_60(field_0c), field_64(0) {}
inline WhizBySoundEvent::WhizBySoundEvent()
    : field_3c(0), field_40(0), field_44(0), field_48(field_0c), field_4c(0), field_50(field_0c) {}

namespace dwi {
template <> inline void list_node<VehicleMvmtSoundEvent>::CopyValue(const VehicleMvmtSoundEvent &event) {
    new (&data) VehicleMvmtSoundEvent(event);
}
}

inline VehicleMvmtSoundMan::VehicleMvmtSoundMan() : nextID(1) {
    sounds.reserve(64);
}

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_npcVocalMan)) NPCVocalMan;
        new (StartupStorage(s_vehSoundMan)) VehicleMvmtSoundMan;
        new (StartupStorage(s_soundEntries)) SoundEntryPool;
        new (StartupStorage(s_soundEntries2)) SoundEntryPool;
        new (StartupStorage(ScriptSoundAliasEvent::s_entries)) dwi::list<SoundEntry *>;
        new (StartupStorage(ScriptDialogSoundAliasEvent::s_entries)) dwi::list<SoundEntry *>;
        new (StartupStorage(GunshotSoundEvent::s_npcActiveGunshots)) dwi::list<unsigned int>;
        new (StartupStorage(GunshotSoundEvent::s_playerActiveGunshots)) dwi::list<unsigned int>;
        new (StartupStorage(ProjImpactSoundEvent::s_activeProjImpacts)) dwi::list<unsigned int>;
        new (StartupStorage(s_activeWhizBys)) dwi::list<WhizBySoundEvent>;
        for (int i = 0; i < 32; ++i)
            new (StartupStorage(vocalData[i])) VocalEntry;
        new (StartupStorage(AmbientStreamSoundEvent::s_entries)) dwi::list<SoundEntry *>;
        new (StartupStorage(oldAmbiences)) dwi::list<SoundEntry *>;
        new (StartupStorage(AmbientStreamSoundEvent::s_ActiveAmbiences)) dwi::list<unsigned int>;
        new (StartupStorage(VehicleMvmtSoundEvent::s_entries)) dwi::list<SoundEntry *>;
    }
}
