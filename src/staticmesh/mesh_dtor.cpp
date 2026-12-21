// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "profile.h"
#include <vector>
#define STATIC_MESH_DECLARATIONS_ONLY
#include "StaticMesh.h"
#include "EAGLLoader.h"
// The loader pair immediately follows the two part pointers in the mesh image.
struct MeshLoaders {
    unsigned int unknown[10];
    EALA::Resource::Pointer<EALA::EAGLLoader> loaders[2];
};
class MaterialAnim {
  public:
    unsigned int unknown[5];
    _STL::vector<void *> *bindings;
};
CStaticMesh::~CStaticMesh() {
    if (mesh) {
        if (mesh->materialAnims) {
            for (int i = 0; i < mesh->materialAnims->count; ++i) {
                MaterialAnim *anim = mesh->materialAnims->anims[i];
                delete anim->bindings;
                anim->bindings = 0;
            }
        }
        for (int i = 0; i < 2; i++) {
            reinterpret_cast<MeshLoaders *>(mesh)->loaders[i] = 0;
        }
    }
}
