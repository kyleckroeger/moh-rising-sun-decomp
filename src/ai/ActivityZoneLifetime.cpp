// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "AIModuleConstruction.h"

CAIActivityZone::CAIActivityZone() {
    mode = 0;
    node = 0;
    radius = 0.0f;
}

CAIActivityZone::~CAIActivityZone() { node = 0; }
