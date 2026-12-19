// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "../game-containers/EALAResource.h"

namespace EALA { namespace Character { class Mesh; } }

// Local view to model the reference-counted argument and member without
// introducing owning pointer destructors into the shared soldier layout.
typedef EALA::Resource::Pointer<EALA::Character::Mesh> MeshPointer;
class CSoldierObject {
  public:
    unsigned char unknown_00[0xf78];
    MeshPointer headMesh;
    void BindHeadMesh(MeshPointer);
};

void CSoldierObject::BindHeadMesh(MeshPointer mesh) {
    headMesh = mesh;
}
