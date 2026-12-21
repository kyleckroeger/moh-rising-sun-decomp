// Shared allocation policy for pumhandler.cpp. See docs/Objectives.md.
#ifndef GAME_SUBTITLE_ALLOCATION_H
#define GAME_SUBTITLE_ALLOCATION_H
#include "SubtitleQueue.h"

// The allocator label and the queue's zero literal have separate addresses.
static const char allocatorLabel[] __attribute__((section(".rodata.allocator"), aligned(4))) =
    "source/tl/dwi_memory.h:56";

namespace dwi {
template <> inline list_node<QueuedSubtitle> *list<QueuedSubtitle>::AllocateNodes(int size) {
    return (list_node<QueuedSubtitle> *)DWI_allocalign(allocatorLabel, size * sizeof(list_node<QueuedSubtitle>), 16, 1024);
}
} // namespace dwi

#endif
