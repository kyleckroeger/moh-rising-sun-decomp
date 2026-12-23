// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEPackageReader.h"
FEChunk *FEPackageReader::FindChild(FEChunk *parent, unsigned long id) {
    FEChunk *end = (FEChunk *)((char *)parent + FESwap(parent->size)) + 1;
    FEChunk *child = parent + 1;
    // The target reads the sentinel header at end as well as the children.
    while (FESwap(child->id) != id && child != end)
        child = (FEChunk *)((char *)child + FESwap(child->size)) + 1;
    if (FESwap(child->id) == id) return child;
    return 0;
}
