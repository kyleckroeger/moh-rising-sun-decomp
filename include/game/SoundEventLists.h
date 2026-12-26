// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#ifndef GAME_SOUND_EVENT_LISTS_H
#define GAME_SOUND_EVENT_LISTS_H
#include "PlacementNew.h"
#include "Moh3SoundEvents.h"
#include "NPCVocal.h"

// Nontrivial payloads are constructed in place in reused list nodes.
namespace dwi {
template <> inline void list_node<WhizBySoundEvent>::DestroyValue() {
    data.WhizBySoundEvent::~WhizBySoundEvent();
}
template <> inline void list_node<WhizBySoundEvent>::CopyValue(const WhizBySoundEvent &value) {
    new (Place(&data)) WhizBySoundEvent(value);
}
template <> inline void list_node<NPCVocalData>::DestroyValue() {
    data.NPCVocalData::~NPCVocalData();
}
template <> inline void list_node<NPCVocalData>::CopyValue(const NPCVocalData &value) {
    new (Place(&data)) NPCVocalData(value);
}
template <> inline void list_node<VehicleMvmtSoundEvent>::DestroyValue() {
    data.VehicleMvmtSoundEvent::~VehicleMvmtSoundEvent();
}
template <> inline void list_node<VehicleMvmtSoundEvent>::CopyValue(const VehicleMvmtSoundEvent &value) {
    new (Place(&data)) VehicleMvmtSoundEvent(value);
}
} // namespace dwi

static inline void RemoveOldest(dwi::list<unsigned int> &handles) {
    g_SoundMan.GetSchedule().RemoveSound(handles.head.prev->data);
    handles.erase(handles.head.prev);
}
#endif
