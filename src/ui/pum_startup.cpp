// AI-assisted reconstruction from GR8E69 pumhandler.cpp. See docs/Objectives.md.
#include "SubtitleAllocation.h"

void StartupSubtitles() {
    g_subtitle_queue.reserve(20);
    g_subtitle_queue_initialized = 1;
}
