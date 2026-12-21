// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "CompartmentStorage.h"
#include "EAGLDynamicLoader.h"
#include "CompartmentInstanceData.h"
#include "CompartmentSymbols.h"

extern CCompartment g_GlobalCpt;
struct CompartmentMaterials {
    struct Material {
        unsigned int unknown00[4], updateFrame;
        _STL::vector<void *> *bindings;
        int model, firstGroup, index, count;
        struct Entry {
            unsigned int words[7];
        } entries[1];
    };
    int count;
    Material *entries[1];
};

typedef _STL::vector<AnimShape> ShapeList;
static inline void RemoveFiles(CompartmentModelData *table) {
    int count = table->count;
    CompartmentModelData::Entry *files = table->entries;
    for (int i = 0; i < count; ++i) {
        EAGL::DynamicLoader::UnRegisterShapes((char *)files[i].data);
    }
}

static inline int TextureCount(const EAGL::Model::TARList &list) {
    return list.count;
}
void CCompartment::DeInit() {
    drawEnabled = 0;

    for (ShapeList::iterator it = g_GlobalCpt.animShapes.begin(); it != g_GlobalCpt.animShapes.end();
         ++it) {
        for (unsigned int i = 0; i < models.size(); ++i) {
            EAGL::Model::TARList tars = models[i]->GetTARList(it->name);
            for (int j = 0; j < TextureCount(tars); ++j) {
                it->UnRegisterTAR(tars[j]);
            }
        }
    }
    ShapeList &animated = animShapes;
    animated.~ShapeList();
    new (&animated) ShapeList;
    for (ShapeList::iterator it = g_GlobalCpt.swapShapes.begin(); it != g_GlobalCpt.swapShapes.end();
         ++it) {
        for (unsigned int i = 0; i < models.size(); ++i) {
            EAGL::Model::TARList tars = models[i]->GetTARList(it->name);
            for (int j = 0; j < TextureCount(tars); ++j) {
                it->UnRegisterTAR(tars[j]);
            }
        }
    }

    if (primerTable) {
        if (this != &g_GlobalCpt && primerTable->materials) {
            for (int i = 0; i < primerTable->materials->count; ++i) {
                delete primerTable->materials->entries[i]->bindings;
            }
        }
        if (primerTable) {
            if (primerTable->animated && !primerTable->models) {
                RemoveFiles(primerTable->animated);
            }
            if (primerTable->registered && !primerTable->models) {
                RemoveFiles(primerTable->registered);
            }
            if (!primerTable->models && primerTable->textures) {
                EAGL::DynamicLoader::UnRegisterShapes((char *)primerTable->textures);
            }
            primerTable = 0;
        }
    }
    DeleteInstanceLoaders();
    if (symbols) {
        delete symbols;
        symbols = 0;
    }
}
