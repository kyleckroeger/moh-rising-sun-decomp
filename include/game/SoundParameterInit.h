// GR8E69 parameter constructors and whiz-by list defaults. See docs/Sound.md.
// Keep the two default floats separate from the aligned conversion literal
// or allocator label. The zero already stored at +0x0c also supplies +0x28.
#ifndef GAME_SOUND_PARAMETER_INIT_H
#define GAME_SOUND_PARAMETER_INIT_H
#include "Moh3SoundEvents.h"

static const float eventZero[] __attribute__((section(".rodata.event_defaults"), aligned(4))) = {0.0f};
static const float eventVolume[] __attribute__((section(".rodata.event_defaults"), aligned(4))) = {1.0f};

#endif
