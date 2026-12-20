// AI-assisted GR8E69 reconstruction. See docs/research/character-mesh.md.
#include "profile.h"
#include "CharacterMesh.h"

extern "C" char *SHAPE_name(void *, int, char *);
struct ShapeFile {
    unsigned int unknown_00[2];
    int count;
    unsigned int unknown_0c;
    struct Entry {
        char name[4];
        unsigned int offset;
    } entries[1];
};

namespace EALA {
namespace Character {

void Mesh::Bind(ShapeFile *file) {
    int count = file->count;
    for (int i = 0; i < count; ++i) {
        ShapeFile::Entry &entry = file->entries[i];
        SHAPE *shape = (SHAPE *)((char *)file + entry.offset);
        char name[5];
        SHAPE_name(file, i, name);
        name[4] = 0;
        shapes[shape] = model->GetTARList(name);
    }
}

} // namespace Character
} // namespace EALA
