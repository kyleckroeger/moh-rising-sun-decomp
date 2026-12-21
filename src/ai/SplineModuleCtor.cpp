// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "AIModuleConstruction.h"

CAISplinePathModule::CAISplinePathModule(CAIPhysics *movement, CAIAreaPathFinding *areas,
                                         CAILocomotion *walking, BSObject *script) {
    areaPathFinding = areas;
    locomotion = walking;
    physics = movement;
    scriptObject = script;
    walking->RegisterWalkType(this);
}
