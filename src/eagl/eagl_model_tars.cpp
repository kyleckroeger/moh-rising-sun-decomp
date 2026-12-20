// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#ifdef DECOMP_COMPARE
#include "EAGLModelShapes.h"
#include <string.h>

namespace EAGL {
Model::TARList Model::GetTARList(const char *name) const {
    TARList result;
    if (name) {
        ModelShape_iterator it(shapeDirectory, variation), end = shapeEnd();
        for (; it != end; ++it) {
            if (strcmp((*it).name, name) == 0) {
                result = *it;
                return result;
            }
        }
    }
    return result;
}
}
#endif
