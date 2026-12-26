// Shared inline construction seen in event callers, including ThrownBulletCommit.
// No standalone constructor is claimed. See docs/research/audio-scheduling.md.
#ifndef GAME_SOUND_EVENT_INIT_H
#define GAME_SOUND_EVENT_INIT_H
#include "Moh3SoundEvents.h"

#ifdef GAME_WHOLE_FILE
inline GunshotSoundEvent::GunshotSoundEvent()
    : field_3c(1), field_40(0), field_44(0), field_48(0), field_4c(0) {}
inline ChangeWeaponSoundEvent::ChangeWeaponSoundEvent() : field_3c(1) {}
#endif
#endif
