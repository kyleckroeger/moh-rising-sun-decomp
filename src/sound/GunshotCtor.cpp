// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundParameterInit.h"

struct AEMS_GUNSHOT {
    int unknown, field_04, field_08, field_0c, field_10, field_14, field_18, field_1c;
};

GunshotSoundEvent::GunshotSoundEvent(const AEMS_GUNSHOT *event) {
    field_24 = event->field_0c;
    field_28 = event->field_14;
    field_40 = event->field_10;
    field_44 = event->field_18;
    field_3c = event->field_04;
    field_48 = event->field_1c;
}
