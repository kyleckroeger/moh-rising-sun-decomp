// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEMessageResponse.h"
long FEMessageResponse::FindConditionBranchTarget(unsigned long index) const {
    if (index == count - 1) return count;
    unsigned long i = index;
    int depth = 1;
    do {
        unsigned long id = responses[++i].id;
        switch (id) {
        case 0x300: case 0x301: ++depth; break;
        case 0x500: if (depth == 1) depth = 0; break;
        case 0x501: --depth; break;
        }
    } while (i < count && depth);
    return i;
}
