// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "EAGLModelShapes.h"
#include <string.h>

namespace EAGL {
Model::TARList Model::GetTARList(const char *name) const {
    TARList result;
    if (name) {
        ModelShape_iterator it = FirstShape(this), end = LastShape(this);
        for (; it != end; AdvanceShapeRecord(it.record)) {
            if (strcmp((*it).name, name) == 0) {
                result = *it;
                return result;
            }
        }
    }
    return result;
}
} // namespace EAGL
