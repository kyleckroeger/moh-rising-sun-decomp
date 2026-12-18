// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventCopy.h"

WhizBySoundEvent::WhizBySoundEvent(const WhizBySoundEvent &other)
    : Moh3SoundEvent(other) {
    *this = other;
}

WhizBySoundEvent &WhizBySoundEvent::operator=(const WhizBySoundEvent &other) {
    field_3c = other.field_3c;
    field_40 = other.field_40;
    field_44 = other.field_44;
    field_48 = other.field_48;
    field_4c = other.field_4c;
    field_50 = other.field_50;
    return *this;
}
