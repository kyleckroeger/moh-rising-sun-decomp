// GR8E69 parameter constructors and whiz-by list defaults. See docs/Sound.md.
// Keep the two default floats separate from the aligned conversion literal
// or allocator label. The zero already stored at +0x0c also supplies +0x28.
#ifndef GAME_SOUND_PARAMETER_INIT_H
#define GAME_SOUND_PARAMETER_INIT_H
#include "Moh3SoundEvents.h"

static const float eventZero[] __attribute__((section(".rodata.event_defaults"), aligned(4))) = {0.0f};
static const float eventVolume[] __attribute__((section(".rodata.event_defaults"), aligned(4))) = {1.0f};

inline SoundEvent::SoundEvent() : emitter(0), listener(0), field_08(0), field_1c(0) {
    int *p = field_10;
    for (int i = 3; i != 0; --i) *p++ = 0;
    field_0c = eventZero[0];
}
inline SoundAliasEvent::SoundAliasEvent() : SoundEvent(), alias(0) {}
inline Moh3SoundEvent::Moh3SoundEvent() : field_24(0), field_28(field_0c), field_2c(1),
    field_30(0), volume(eventVolume[0]), field_38(1) {}
#endif
