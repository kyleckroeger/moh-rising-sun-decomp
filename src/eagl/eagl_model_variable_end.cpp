// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "EAGLModel.h"
#include <string.h>
namespace EAGL {
Model::VariableTable::Iterator Model::VariableTable::find_end(const char *prefix) const {
    Iterator it = end();
    // Compare 32-bit addresses so the reverse sentinel is never dereferenced.
    unsigned int before = reinterpret_cast<unsigned int>(variables) - sizeof(Variable);
    for (;;) {
        it.variable =
            reinterpret_cast<Variable *>(reinterpret_cast<unsigned int>(it.variable) - sizeof(Variable));
        if (reinterpret_cast<unsigned int>(it.variable) == before) {
            break;
        }
        const char *candidate = it.variable->name;
        if (!strncmp(prefix, candidate, strlen(prefix))) {
            ++it.variable;
            return it;
        }
    }
    return end();
}
} // namespace EAGL
