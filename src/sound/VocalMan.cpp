// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "PlacementNew.h"
#include "NPCVocal.h"

static const char allocatorLabel[] __attribute__((section(".rodata.allocator"), aligned(4))) =
    "source/tl/dwi_memory.h:56";

namespace dwi {
template <> inline list_node<NPCVocalData> *list<NPCVocalData>::AllocateNodes(int size) {
    return (list_node<NPCVocalData> *)DWI_allocalign(allocatorLabel, size * sizeof(list_node<NPCVocalData>), 16, 1024);
}
template <> inline list_node<RecentSoundRecord> *list<RecentSoundRecord>::AllocateNodes(int size) {
    return (list_node<RecentSoundRecord> *)DWI_allocalign(allocatorLabel, size * sizeof(list_node<RecentSoundRecord>), 16, 1024);
}
template <> inline void list_node<NPCVocalData>::DestroyValue() {
    data.NPCVocalData::~NPCVocalData();
}
template <> inline void list_node<NPCVocalData>::CopyValue(const NPCVocalData &value) {
    new (&data) NPCVocalData(value);
}
} // namespace dwi

NPCVocalMan::NPCVocalMan() : paused(0) {
    recent.reserve(75);
    playing.reserve(32);
}
