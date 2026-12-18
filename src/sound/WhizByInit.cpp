// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventLists.h"
#include "SoundParameterInit.h"

extern dwi::list<WhizBySoundEvent> s_activeWhizBys;

inline WhizBySoundEvent::WhizBySoundEvent()
    : field_3c(0), field_40(0), field_44(0), field_48(field_0c), field_4c(0), field_50(field_0c) {}

void WhizBySoundEvent::InitStaticData() {
    s_activeWhizBys.clear();
    s_activeWhizBys.reserve(3);
}
