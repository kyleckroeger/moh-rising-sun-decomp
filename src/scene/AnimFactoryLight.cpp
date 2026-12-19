// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "AnimFactoryDefinition.h"

namespace EALA {
namespace Character {
class Mesh : public Resource {
  public:
    static Resource::Pointer<Mesh> Alloc(const char *, bool);
    void Hide(const char *);
};
class SkeletonData : public Resource {
  public:
    static Resource::Pointer<SkeletonData> Alloc(const char *);
};
}
}

static inline float Optional(TLTResourceEntry *entry) {
    return entry->count > 0 ? FactoryValue(entry) : 0.0f;
}

void CAnimObjectFactory::InitLightAnimObject(LevelFileContentsStruct_ *level, int index) {
    CAnimObjDef *def = definitions + index;
    def->contents = level;
    def->id = level->data[3]->value;
    def->skeleton = SkeletonData::Alloc((const char *)level->data[0]->value);
    def->body = Mesh::Alloc((const char *)level->data[1]->value, true);
    LoadTextures(level, 2, def->body);
    def->value24 = -1;
    def->value20 = -1;
    if (level->data[9]->count > 0)
        def->visible = level->data[9]->value;
    else
        def->visible = 0;
    def->radius = Optional(level->data[10]);
    def->z = Optional(level->data[11]);
    def->y = Optional(level->data[12]);
    LoadCollisionData(level, def, true);
    if (level->data[8]->count > 0 && !(FactoryValue(level->data[8]) <= 0.0f))
        def->scale = FactoryValue(level->data[8]);
    else
        def->scale = 1.0f;
    for (int i = 0; i < level->data[7]->count; i++) {
        const char *name = (const char *)level->data[7]->values[i];
        if (name)
            def->body->Hide(name);
    }
}
