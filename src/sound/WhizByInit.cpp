// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "PlacementNew.h"
#include "SoundParameterInit.h"

extern dwi::list<WhizBySoundEvent> s_activeWhizBys;

inline WhizBySoundEvent::WhizBySoundEvent()
    : field_3c(0), field_40(0), field_44(0), field_48(field_0c), field_4c(0), field_50(field_0c) {}

namespace dwi {
template <> inline void list_node<WhizBySoundEvent>::DestroyValue() {
    data.WhizBySoundEvent::~WhizBySoundEvent();
}
template <> inline void list_node<WhizBySoundEvent>::CopyValue(const WhizBySoundEvent &value) {
    new (&data) WhizBySoundEvent(value);
}
} // namespace dwi

void WhizBySoundEvent::InitStaticData() {
    s_activeWhizBys.clear();
    s_activeWhizBys.reserve(3);
}
