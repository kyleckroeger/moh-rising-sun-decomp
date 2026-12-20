// AI-assisted GR8E69 reconstruction. See docs/research/character-mesh.md.
#include "profile.h"
#include "CharacterMesh.h"

namespace EALA {
namespace Character {

Resource::Pointer<Mesh> Mesh::Alloc(const char *name, bool flag) {
    return new ("source/Character/Mesh.cpp:29") Mesh(name, flag);
}

} // namespace Character
} // namespace EALA
