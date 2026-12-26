// Inline alias and parameter defaults for sound.cpp. See docs/Sound.md.
#ifndef GAME_SOUND_PLAYBACK_INIT_H
#define GAME_SOUND_PLAYBACK_INIT_H
#include "SoundAliasEvent.h"

inline SoundEvent::SoundEvent() : emitter(0), listener(0), field_08(0), field_1c(0) {
    for (int i = 3; i; --i)
        field_10[3 - i] = 0;
    field_0c = 0.0f;
}
inline SoundAliasEvent::SoundAliasEvent() : SoundEvent(), alias(0) {}
inline SoundAliasEvent::~SoundAliasEvent() {}
#endif
