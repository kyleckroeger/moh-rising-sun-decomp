// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventInit.h"

struct AEMS_RELOADEVENT1 {
    int unknown, field_04, field_08, field_0c;
};

ReloadSoundEvent::ReloadSoundEvent(const AEMS_RELOADEVENT1 *event) {
    field_30 = event->field_04;
    field_24 = event->field_08;
    field_28 = event->field_0c;
}
