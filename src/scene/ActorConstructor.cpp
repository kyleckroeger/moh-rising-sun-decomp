// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "ActorConstruction.h"

CAnimObject::CAnimObject() : scale(1.0f), choreographer(this) {
    stateDone = 1;
    poseEvaluated = 0;
    animatedVolume = 0;
}
