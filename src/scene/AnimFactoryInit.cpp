// AI-assisted partial reconstruction from GR8E69. See docs/SceneObjects.md.
#if defined(DECOMP_COMPARE)
#include "AnimFactoryDefinition.h"
#include "GameSettings.h"

extern "C" void *DWI_alloc(const char *, unsigned int, int);
extern "C" int strcasecmp(const char *, const char *);
long long MathFunRandomI64(long long, long long);
void *TLT_LoadFromRepository(const char *, int *, bool *);
extern int g_staticObjCount;
struct StaticMesh;
class CStaticMesh {
  public:
    unsigned char storage[28];
    void *operator new(unsigned int n, const char *tag) { return DWI_alloc(tag, n, 1024); }
    CStaticMesh(StaticMesh *, bool);
};

static const char meshExt[] __attribute__((section(".rodata.mesh"), aligned(4))) = "msh";

void CAnimObjectFactory::InitAnimObject(LevelFileContentsStruct_ *level, int index) {
    CAnimObjDef *def = definitions + index;
    definitions[index].contents = level;
    definitions[index].id = level->data[14]->value;
    definitions[index].value24 = level->data[6]->value;
    LoadSkeleton(level, def);
    LoadBody(level, def);
    LoadHead(level, def);
    LoadTextures(level, 2, def->body);
    LoadTextures(level, 4, def->head);
    LoadTextures(level, 22, def->body);
    if (level->data[7]->value) {
        int size;
        bool cached;
        bool loaded = false;
        if (g_cheats.unknown_18 && g_staticObjCount > 0) {
            int which = MathFunRandomI64(1, g_staticObjCount);
            int count = 1;
            LevelFileContentsStruct_ *entry = 0;
            // The original assumes at least three characters for non-null names.
            do {
                entry = TLT_FindNextResourceByType((TLTResourceID)24, entry);
                if (!entry)
                    break;
                const char *name = (const char *)entry->data[1]->value;
                if (name && !strcasecmp(name + (strlen(name) - 3), meshExt)) {
                    if (count >= which) {
                        StaticMesh *mesh = (StaticMesh *)TLT_LoadFromRepository((const char *)entry->data[1]->value,
                                                                              &size, &cached);
                        definitions[index].helmet = new ("source/object/AnimObjFactory.cpp:608") CStaticMesh(mesh, !cached);
                        loaded = true;
                        break;
                    }
                    count++;
                }
            } while (entry);
        }
        if (!loaded) {
            StaticMesh *mesh = (StaticMesh *)TLT_LoadFromRepository((const char *)level->data[7]->value, &size, &cached);
            definitions[index].helmet = new ("source/object/AnimObjFactory.cpp:618") CStaticMesh(mesh, !cached);
        }
    } else {
        definitions[index].helmet = 0;
    }
    definitions[index].offset.x = FactoryValue(level->data[8]);
    definitions[index].offset.y = FactoryValue(level->data[9]);
    definitions[index].offset.z = FactoryValue(level->data[10]);
    LoadCollisionData(level, def, false);
    if (level->data[23]->count > 0 && !(FactoryValue(level->data[23]) <= 0.0f))
        definitions[index].scale = FactoryValue(level->data[23]);
    else
        definitions[index].scale = 1.0f;
}
#endif
