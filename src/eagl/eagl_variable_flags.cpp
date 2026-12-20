// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "EAGLModel.h"

namespace EAGL {
bool Model::Variable::IsModifiable() const {
    return (flags & 3) != 0;
}
}
