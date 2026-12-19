// AI-assisted reconstruction from GR8E69. Frontline references and changes in docs/research/frontline-schedules.md.
#include "Sphere.h"

extern "C" void *DWI_alloc(const char *, int, int);
static const char sphereLabel[] __attribute__((section(".rodata.sphere_label"), aligned(4))) =
    "source/volume/sphere.h:29";

IVolume *CVolSphere::Create() const {
    return new (DWI_alloc(sphereLabel, sizeof(CVolSphere), 1024)) CVolSphere;
}
