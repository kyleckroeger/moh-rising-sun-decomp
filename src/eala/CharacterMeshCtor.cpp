// AI-assisted GR8E69 reconstruction. See docs/research/character-mesh.md.
#include "profile.h"
#include "CharacterMesh.h"
#include "EAGLDynamicLoader.h"

class CAnimObjectFactory {
  public:
    void AddDynamicLoaderToRelease(EAGL::DynamicLoader *);
};
extern CAnimObjectFactory g_AnimObjFactory;
extern const char modelType[] __asm__("_Q24EAGL13DynamicLoader.ModelType");

namespace EALA {
namespace Character {

Mesh::Mesh(const char *file, bool flag) : model(0), noSortedPass(1) {
    loader = EAGLLoader::LoadFromFile(file, flag);
    if (!loader.IsValid())
        return;
    EAGL::DynamicLoader *resource = loader->dynamicLoader;
    g_AnimObjFactory.AddDynamicLoaderToRelease(resource);
    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    if (!resource->GetNextSymbol(modelType, index, symbol))
        return;
    model = (EAGL::Model *)symbol.data;
    if (!model)
        return;
    for (int i = 0; i < model->groupCount; ++i) {
        Geometry g;
        const char *name = model->GroupName(i);
        g.group = model->GetGroup(i);
        if (*name == '*') {
            ++name;
            g.firstPass = 0;
            noSortedPass = 0;
        }
        geometry[name] = g;
    }
}

} // namespace Character
} // namespace EALA
