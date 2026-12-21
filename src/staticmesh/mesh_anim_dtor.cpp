// AI-assisted GR8E69 reconstruction. See docs/research/animation-render-tails.md.
#define STATIC_MESH_DECLARATIONS_ONLY
#include "StaticMesh.h"
#include "MeshLoaders.h"

CStaticAnimMesh::~CStaticAnimMesh() {
    for (int frame = 0; frame < numFrames; ++frame)
        delete reinterpret_cast<MeshLoaders *>(frames[frame]);
    delete[] frames;
}
