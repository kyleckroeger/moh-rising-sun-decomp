// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "AnimFactoryDefinition.h"
#include "AIFilterGlobal.h"
#include <stdlib.h>
#include <stdio.h>

namespace EALA {
namespace Character {
class State : public Resource {
  public:
    static Resource::Pointer<State> Load(const char *);
};
}
}

extern "C" void *DWI_alloc(const char *, unsigned int, int);
extern "C" int strcasecmp(const char *, const char *);
inline void *operator new[](unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }
extern int g_staticObjCount;
int CompareObjectDefinitions(const void *, const void *);

static const char meshExt[] __attribute__((section(".rodata.mesh"), aligned(4))) = "msh";

void CAnimObjectFactory::Init() {
    int count = 0;
    LevelFileContentsStruct_ *entry;
    entry = TLT_FindNextResourceByType((TLTResourceID)22, 0);
    while (entry) {
        count++;
        entry = TLT_FindNextResourceByType((TLTResourceID)22, entry);
    }
    entry = TLT_FindNextResourceByType((TLTResourceID)23, 0);
    while (entry) {
        count++;
        entry = TLT_FindNextResourceByType((TLTResourceID)23, entry);
    }
    entry = TLT_FindNextResourceByType((TLTResourceID)33, 0);
    while (entry) {
        count++;
        entry = TLT_FindNextResourceByType((TLTResourceID)33, entry);
    }
    definitionCount = count;
    entry = TLT_FindNextResourceByType((TLTResourceID)24, 0);
    while (entry) {
        const char *name = (const char *)entry->data[1]->value;
        if (name && !strcasecmp(name + (strlen(name) - 3), meshExt))
            g_staticObjCount++;
        entry = TLT_FindNextResourceByType((TLTResourceID)24, entry);
    }
    if (count > 0) {
        definitions = new ("source/object/AnimObjFactory.cpp:201") CAnimObjDef[count];
        count = 0;
        entry = TLT_FindNextResourceByType((TLTResourceID)22, 0);
        while (entry) {
            InitAnimObject(entry, count);
            count++;
            entry = TLT_FindNextResourceByType((TLTResourceID)22, entry);
        }
        entry = TLT_FindNextResourceByType((TLTResourceID)23, 0);
        while (entry) {
            InitLightAnimObject(entry, count);
            count++;
            entry = TLT_FindNextResourceByType((TLTResourceID)23, entry);
        }
        entry = TLT_FindNextResourceByType((TLTResourceID)33, 0);
        while (entry) {
            InitPlayerWeapon(entry, count);
            count++;
            entry = TLT_FindNextResourceByType((TLTResourceID)33, entry);
        }
    }
    qsort(definitions, definitionCount, sizeof(CAnimObjDef), CompareObjectDefinitions);

    entry = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    int limit = entry->data[46]->value;
    if (limit <= 0)
        limit = 15;
    soldiers.Init(g_aigAIFilterGlobalObject.field10, limit, 0.0f);
    limit = entry->data[56]->value;
    if (limit <= 0)
        limit = 5;
    animated.Init(736, limit, 0.0f);
    limit = entry->data[57]->value;
    if (limit <= 0)
        limit = 6;
    weapons.Init(1096, limit, 0.0f);
    players.Init(g_aigAIFilterGlobalObject.field10, 4, 0.0f);

    entry = TLT_FindNextResourceByType((TLTResourceID)10, 0);
    while (entry) {
        const char *name = (const char *)entry->data[0]->value;
        Resource::Pointer<EALA::Character::State> state = EALA::Character::State::Load(name);
        if (!(EALA::Character::State *)state) {
            char message[512];
            sprintf(message, "WARN: Failed to load anim state load graph %s\n", name);
        }
        entry = TLT_FindNextResourceByType((TLTResourceID)10, entry);
    }
    ReleaseDynamicLoaders();
}
