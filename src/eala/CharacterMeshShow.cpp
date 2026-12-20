// AI-assisted GR8E69 reconstruction. See docs/research/character-mesh.md.
#include "profile.h"
#include "CharacterMesh.h"

namespace EALA {
namespace Character {

void Mesh::Show(const char *name) {
    GeometryMap::iterator it = geometry.find(name);
    if (it != geometry.end())
        it->second.hidden = 0;
}

void Mesh::Hide(const char *name) {
    GeometryMap::iterator it = geometry.find(name);
    if (it != geometry.end())
        it->second.hidden = 1;
}

} // namespace Character
} // namespace EALA
