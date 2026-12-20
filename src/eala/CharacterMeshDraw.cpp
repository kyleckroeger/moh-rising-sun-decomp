// AI-assisted GR8E69 reconstruction. See docs/research/character-mesh.md.
#include "profile.h"
#include "CharacterMesh.h"

// Two method declarations from the texture unit in TARExtension.h.
namespace EAGL {
class TAR {
  public:
    const SHAPE *GetShape() const;
    bool SwapShape(const SHAPE *);
};
} // namespace EAGL

namespace EALA {
namespace Character {

Mesh::~Mesh() {
    loader = Pointer<EAGLLoader>();
}

void Mesh::DrawSetup(bool firstPass) {
    if (!model)
        return;
    {
        for (GeometryMap::iterator i = geometry.begin(), end = geometry.end(); i != end; ++i) {
            GeometryMap::value_type &entry = *i;
            if (entry.second.hidden || entry.second.firstPass != firstPass)
                entry.second.group->visible = 0;
            else
                entry.second.group->visible = 1;
        }
    }
    for (ShapeMap::iterator i = shapes.begin(), last = shapes.end(); i != last; ++i) {
        int count = i->second.count;
        for (int j = 0; j < count; ++j) {
            if (i->second[j].GetShape() != i->first)
                i->second[j].SwapShape(i->first);
        }
    }
}

void Mesh::Draw(CDrawContext &context, bool firstPass) {
    if (model) {
        DrawSetup(firstPass);
        model->Draw(*(MATRIX4 *)context.modelView);
    }
}

} // namespace Character
} // namespace EALA
