// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "../game-containers/EALAResource.h"

namespace EALA { namespace Character { class Mesh; } }

// The same reference-counted resource argument as BindHeadMesh, here on
// the mesh slot that backs CAnimObject::Draw.
typedef EALA::Resource::Pointer<EALA::Character::Mesh> MeshPointer;
class CAnimObject {
  public:
    unsigned char unknown_00[0xc8];
    MeshPointer mesh;
    void BindMesh(MeshPointer);
};

void CAnimObject::BindMesh(MeshPointer value) {
    mesh = value;
}
