// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "EAGLModel.h"
#include <string.h>
namespace EAGL {
Model::VariableTable::Iterator Model::VariableTable::find_first(const char *prefix) const {
    Iterator it(variables);
    for (;;) {
        const Iterator &stop = Iterator(variables + count);
        if (it.variable == stop.variable) {
            break;
        }
        const char *name = it.variable->name;
        if (!strncmp(prefix, name, strlen(prefix))) {
            return it;
        }
        it.variable++;
    }
    return it;
}
} // namespace EAGL
