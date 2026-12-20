// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#ifdef DECOMP_COMPARE
#include "EAGLModel.h"
#include <string.h>

namespace EAGL {
Model::VariableTable::Iterator Model::VariableTable::find_first(const char *prefix) const {
    Iterator it(variables);
    while (it != end()) {
        const char *name = it.variable->name;
        if (!strncmp(prefix, name, strlen(prefix)))
            break;
        ++it.variable;
    }
    return it;
}
}
#endif
