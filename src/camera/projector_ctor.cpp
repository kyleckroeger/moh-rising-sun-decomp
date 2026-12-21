// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "Projector.h"
#include "ProjectorSystemDef.h"
#include "Toilet.h"

// The three embedded matrices each check the same class flag on construction.
static inline CMatrix *InitMatrix(CMatrix *matrix) {
    if (!CMatrix::s_ClassInit) {
        CMatrix::InitClass();
    }
    return matrix;
}
CProjector::CProjector(CProjectorSystemDef &def)
    : unknown_18(0), unknown_1c(0), unknown_20(0), unknown_24(0), unknown_28(0), unknown_2c(0),
      unknown_30(0), unknown_34(0), unknown_38(0), unknown_3c(0) {
    CMatrix *world = InitMatrix(&localToWorld);
    InitMatrix(&projection);
    InitMatrix(&offset);
    definition = &def;
    radius = 10.0f;
    shadowAlpha = 1.0f;
    enabled250 = 1;
    world->GetSlot(0);
    frustumParams[0] = def.resource->data[3]->scalar;
    frustumParams[1] = def.resource->data[4]->scalar;
    frustumParams[2] = def.resource->data[5]->scalar;
    frustumParams[3] = def.resource->data[6]->scalar;
    type = def.resource->data[2]->value;
    UpdateProjection();
}
