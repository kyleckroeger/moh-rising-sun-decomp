// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEPackageReader.h"
int FEPackageReader::ReadTypeSizes() {
    FEChunk *chunk = FindChild(root, 0x53707954);
    if (!chunk) return 1;
    typeCount = FESwap(chunk->size) / sizeof(FETypeSize);
    types = (FETypeSize *)(chunk + 1);
    return 1;
}
