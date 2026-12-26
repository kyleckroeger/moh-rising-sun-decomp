// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "VolFrustum.h"

extern "C" void *DWI_alloc(const char *, int, int);
static const char frustumLabel[] __attribute__((section(".rodata.frustum_label"), aligned(4))) =
    "source/volume/frustum.h:20";

IVolume *CVolFrustum::Create() const {
    return new (DWI_alloc(frustumLabel, sizeof(CVolFrustum), 1024)) CVolFrustum;
}
