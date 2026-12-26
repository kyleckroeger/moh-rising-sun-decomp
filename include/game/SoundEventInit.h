// Shared inline construction seen in event callers, including ThrownBulletCommit.
// No standalone constructor is claimed. See docs/research/audio-scheduling.md.
#ifndef GAME_SOUND_EVENT_INIT_H
#define GAME_SOUND_EVENT_INIT_H
#include "Moh3SoundEvents.h"

inline SoundEvent::SoundEvent() : emitter(0), listener(0), field_08(0), field_1c(0) {
    for (int i = 0; i != 3; ++i) field_10[i] = 0;
    field_0c = 0.0f;
}
inline SoundAliasEvent::SoundAliasEvent() : SoundEvent(), alias(0) {}
inline Moh3SoundEvent::Moh3SoundEvent() : field_24(0), field_28(0.0f), field_2c(1),
    field_30(0), volume(1.0f), field_38(1) {}
#ifdef GAME_WHOLE_FILE
inline PositionSoundEmitter::PositionSoundEmitter() { x = 0.0f; y = 0.0f; z = 0.0f; }
inline PositionSoundEmitter::~PositionSoundEmitter() {}
inline SceneNodeSoundEmitter::SceneNodeSoundEmitter() {}
inline GunshotSoundEvent::GunshotSoundEvent()
    : field_3c(1), field_40(0), field_44(0), field_48(0), field_4c(0) {}
inline ChangeWeaponSoundEvent::ChangeWeaponSoundEvent() : field_3c(1) {}
#endif
#endif
