// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundParameterInit.h"

struct AEMS_PROJIMPACTEVENT {
    int unknown, field_04, field_08, field_0c, field_10;
};

ProjImpactSoundEvent::ProjImpactSoundEvent(const AEMS_PROJIMPACTEVENT *event) {
    field_3c = event->field_04;
    field_2c = event->field_10;
    field_24 = event->field_0c;
    field_28 = event->field_08;
}
