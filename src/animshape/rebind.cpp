// AI-assisted reconstruction from GR8E69; see docs/research/broad-source-sweep.md.
#include "AnimShapeSetup.h"

void AnimShape::RebindTARs() {
    if (dirty) {
        SHAPE *old = boundShape;
        boundShape = pendingShape;
        pendingShape = old;
        dirty = 0;
        for (_STL::vector<EAGL::TAR *>::iterator it = tars.begin(); it != tars.end(); ++it)
            (*it)->SwapShape(boundShape);
    }
}
