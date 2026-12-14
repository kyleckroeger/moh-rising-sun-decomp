// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

int ScriptSoundAliasEvent::SendEvent() {
    field_10[2] = -1;
    return SoundAliasEvent::SendEvent();
}
