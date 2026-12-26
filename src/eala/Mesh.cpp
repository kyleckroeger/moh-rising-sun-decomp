// AI-assisted reconstruction of source/Character/Mesh.cpp; see docs/Animation.md.
#include "profile.h"
#include <map>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "CRC.h"
#include "CharacterMesh.h"
#include "EAGLDynamicLoader.h"
#include "TARExtension.h"
#include "ShapeFile.h"

namespace EALA {
namespace Character {

Resource::Pointer<Mesh> Mesh::Alloc(const char *name, bool flag) {
    return new ("source/Character/Mesh.cpp:29") Mesh(name, flag);
}

} // namespace Character
} // namespace EALA

class CAnimObjectFactory {
  public:
    void AddDynamicLoaderToRelease(EAGL::DynamicLoader *);
};
extern CAnimObjectFactory g_AnimObjFactory;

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
    if (!resource->GetNextSymbol(EAGL::DynamicLoader::ModelType, index, symbol))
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
