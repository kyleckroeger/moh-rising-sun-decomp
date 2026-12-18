// AI-assisted reconstruction from GR8E69 pumhandler.cpp. See docs/Objectives.md.
#include "SubtitleQueue.h"

// The allocator label and the queue's zero literal have separate addresses.
static const char allocatorLabel[] __attribute__((section(".rodata.allocator"), aligned(4))) =
    "source/tl/dwi_memory.h:56";

namespace dwi {
template <> inline list_node<QueuedSubtitle> *list<QueuedSubtitle>::AllocateNodes(int size) {
    return (list_node<QueuedSubtitle> *)DWI_allocalign(allocatorLabel, size * sizeof(list_node<QueuedSubtitle>), 16, 1024);
}
} // namespace dwi

void StartupSubtitles() {
    g_subtitle_queue.reserve(20);
    g_subtitle_queue_initialized = 1;
}
