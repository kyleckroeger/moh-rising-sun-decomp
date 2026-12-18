// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLProfiler.h"

using namespace EAGL;

void ProfilerRegion::AddRegionToList() {
    next = gFirstRegion;
    gFirstRegion = this;
}

void ProfilerRegion::RemoveRegionFromList() {
    if (gFirstRegion == this) {
        gFirstRegion = next;
    } else {
        ProfilerRegion* prev = gFirstRegion;
        while (prev->next != this && prev->next)
            prev = prev->next;
        if (prev->next == this)
            prev->next = next;
    }
}
