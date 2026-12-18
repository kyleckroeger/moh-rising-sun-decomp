// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundParameterInit.h"

struct AEMS_OPCODESEVENT1 {
    int unknown, field_04, field_08, field_0c, field_10, field_14;
};

OpCodesSoundEvent::OpCodesSoundEvent(const AEMS_OPCODESEVENT1 *event) {
    field_30 = event->field_04;
    field_2c = event->field_08;
    field_38 = event->field_0c;
    field_24 = event->field_10;
    field_28 = event->field_14;
}
