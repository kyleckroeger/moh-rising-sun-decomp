// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
// The 112-byte records and inferred field names follow StaticFactoryAllocate.cpp.
#include "FactoryAllocation.h"
#include "StaticMesh.h"
#include "Toilet.h"
#include <stdlib.h>

extern "C" void *DWI_alloc(const char *, unsigned int, int);
inline void *operator new[](unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }

struct MotionData;
class CStaticObject;
class PickupInfo;
struct LevelFileFields_;
class CAnyStaticMesh {
  public:
    int type;
    unsigned char storage[40];
    CStaticMesh *ptr() { return type < 0 ? 0 : (CStaticMesh *)storage; }
    CAnyStaticMesh() { type = -1; }
    ~CAnyStaticMesh();
};

struct StaticObjectDefinition {
    CAnyStaticMesh mesh;
    int id;
    int flags;
    MotionData *motion;
    LevelFileContentsStruct_ *level;
    LevelFileContentsStruct_ *helmet;
    int variant;
    int value44, value48, value4c, value50;
    int value54, value58, value5c, value60;
    int aim;
    float aimValue;
    int value6c;
};

class CStaticObjectFactory {
  public:
    static CGameObjectFactory m_StaticObjectFactory;
    static CGameObjectFactory m_ThrownObjectFactory;
    static CGameObjectFactory m_RecycledThrownObjectFactory;
    static CGameObjectFactory m_AttachObjectFactory;
    static CGameObjectFactory m_HierObjectFactory;
    static CGameObjectFactory m_TankObjectFactory;
    static CGameObjectFactory m_HierAnimObjectFactory;
    static CStaticObject *AllocateStaticObject(int, int, PickupInfo *);
    static void Init();
};

extern StaticObjectDefinition *g_pStaticObjectTemplates;
extern int g_numTemplates;
extern int g_bInMultiplayerMode;
extern CStaticObject *g_pStaticObjectGrenade, *g_pStaticObjectBazooka, *g_pStaticObjectStickGrenade,
    *g_pStaticObjectKnife, *g_pStaticObjectWrench;
int CompareStaticObjectDefinitions(const void *, const void *);
MotionData *InitMotionData(const char *);
void InitMeshData(CAnyStaticMesh &, const LevelFileFields_ *, int);

static inline bool IsSet(const TLTResourceEntry *entry) { return entry->value; }

static inline const char *File(LevelFileContentsStruct_ *entry, int index) { return (const char *)entry->data[index]->value; }

void CStaticObjectFactory::Init() {
    LevelFileContentsStruct_ *helmet;
    LevelFileContentsStruct_ *entry;
    LevelFileContentsStruct_ *objects = TLT_FindNextResourceByType((TLTResourceID)24, 0);
    while (objects) {
        if (objects->data[1]->value)
            g_numTemplates++;
        objects = TLT_FindNextResourceByType((TLTResourceID)24, objects);
    }
    LevelFileContentsStruct_ *equipment = TLT_FindNextResourceByType((TLTResourceID)33, 0);
    while (equipment) {
        g_numTemplates++;
        equipment = TLT_FindNextResourceByType((TLTResourceID)33, equipment);
    }
    LevelFileContentsStruct_ *helmets = TLT_FindNextResourceByType((TLTResourceID)22, 0);
    while (helmets) {
        if (helmets->data[7]->value)
            g_numTemplates++;
        helmets = TLT_FindNextResourceByType((TLTResourceID)22, helmets);
    }
    LevelFileContentsStruct_ *variants = TLT_FindNextResourceByType((TLTResourceID)35, 0);
    while (variants) {
        g_numTemplates += variants->data[0]->value;
        variants = TLT_FindNextResourceByType((TLTResourceID)35, variants);
    }
    LevelFileContentsStruct_ *pickups = TLT_FindNextResourceByType((TLTResourceID)20, 0);
    while (pickups) {
        if (pickups->data[0]->value)
            g_numTemplates++;
        pickups = TLT_FindNextResourceByType((TLTResourceID)20, pickups);
    }
    if (g_numTemplates > 0) {
        g_pStaticObjectTemplates = new ("source/object/staticobjfactory.cpp:737") StaticObjectDefinition[g_numTemplates];
        int index = 0;
        objects = TLT_FindNextResourceByType((TLTResourceID)24, 0);
        while (objects) {
            if (objects->data[1]->value) {
                g_pStaticObjectTemplates[index].id = objects->data[2]->value;
                g_pStaticObjectTemplates[index].flags = objects->data[3]->value;
                g_pStaticObjectTemplates[index].variant = -1;
                g_pStaticObjectTemplates[index].level = objects;
                g_pStaticObjectTemplates[index].value44 = objects->data[7]->value;
                if (!g_bInMultiplayerMode)
                    g_pStaticObjectTemplates[index].value48 = objects->data[10]->value;
                else
                    g_pStaticObjectTemplates[index].value48 = objects->data[11]->value;
                g_pStaticObjectTemplates[index].value4c = objects->data[8]->value;
                g_pStaticObjectTemplates[index].value50 = objects->data[9]->value;
                g_pStaticObjectTemplates[index].value54 = objects->data[12]->value;
                g_pStaticObjectTemplates[index].value58 = objects->data[13]->value;
                g_pStaticObjectTemplates[index].value60 = 0;
                g_pStaticObjectTemplates[index].motion = InitMotionData((const char *)objects->data[6]->value);
                if (objects->data[22]->count > 0)
                    g_pStaticObjectTemplates[index].aim = objects->data[22]->value;
                else
                    g_pStaticObjectTemplates[index].aim = 0;
                if (objects->data[23]->count > 0)
                    g_pStaticObjectTemplates[index].aimValue = *(float *)objects->data[23]->values;
                else
                    g_pStaticObjectTemplates[index].aimValue = 0.0f;
                if (objects->data[14]->count > 0)
                    g_pStaticObjectTemplates[index].value5c = (bool)objects->data[14]->value;
                else
                    g_pStaticObjectTemplates[index].value5c = 0;
                if (objects->data[24]->count > 0)
                    g_pStaticObjectTemplates[index].value6c = objects->data[24]->value;
                else
                    g_pStaticObjectTemplates[index].value6c = 0;
                InitMeshData(g_pStaticObjectTemplates[index].mesh, (LevelFileFields_ *)objects->data[1], objects->data[0]->value);
                if (IsSet(objects->data[4]))
                    g_pStaticObjectTemplates[index].mesh.ptr()->EnableLighting(false);
                if (IsSet(objects->data[5]))
                    g_pStaticObjectTemplates[index].mesh.ptr()->EnableFogging(false);
                index++;
            }
            objects = TLT_FindNextResourceByType((TLTResourceID)24, objects);
        }
        equipment = TLT_FindNextResourceByType((TLTResourceID)33, 0);
        while (equipment) {
            g_pStaticObjectTemplates[index].id = equipment->data[9]->value;
            g_pStaticObjectTemplates[index].flags = 0;
            g_pStaticObjectTemplates[index].motion = 0;
            g_pStaticObjectTemplates[index].level = equipment;
            g_pStaticObjectTemplates[index].variant = -1;
            g_pStaticObjectTemplates[index].value44 = equipment->data[9]->value;
            if (!g_bInMultiplayerMode)
                g_pStaticObjectTemplates[index].value48 = equipment->data[31]->value;
            else
                g_pStaticObjectTemplates[index].value48 = equipment->data[32]->value;
            g_pStaticObjectTemplates[index].value4c = equipment->data[29]->value;
            g_pStaticObjectTemplates[index].value50 = equipment->data[30]->value;
            g_pStaticObjectTemplates[index].value54 = equipment->data[33]->value;
            g_pStaticObjectTemplates[index].value58 = equipment->data[34]->value;
            g_pStaticObjectTemplates[index].value60 = 3;
            g_pStaticObjectTemplates[index].value6c = 4;
            InitMeshData(g_pStaticObjectTemplates[index].mesh, (LevelFileFields_ *)equipment->data[2], 0);
            index++;
            equipment = TLT_FindNextResourceByType((TLTResourceID)33, equipment);
        }

        helmet = TLT_FindNextResourceByTypeAndVal((TLTResourceID)24, 2, 0x7d06eb90, 0);
        helmets = TLT_FindNextResourceByType((TLTResourceID)22, 0);
        while (helmets) {
            if (helmets->data[7]->value) {
                g_pStaticObjectTemplates[index].id = helmets->data[14]->value;
                g_pStaticObjectTemplates[index].flags = 4;
                g_pStaticObjectTemplates[index].motion = 0;
                g_pStaticObjectTemplates[index].level = helmet;
                g_pStaticObjectTemplates[index].helmet = helmets;
                g_pStaticObjectTemplates[index].variant = -1;
                InitMeshData(g_pStaticObjectTemplates[index].mesh, (LevelFileFields_ *)helmets->data[7], 0);
                index++;
            }
            helmets = TLT_FindNextResourceByType((TLTResourceID)22, helmets);
        }
        variants = TLT_FindNextResourceByType((TLTResourceID)35, 0);
        while (variants) {
            for (int i = 0; i < variants->data[0]->value; i++) {
                g_pStaticObjectTemplates[index].id = variants->data[1]->value;
                g_pStaticObjectTemplates[index].flags = variants->data[6 + i * 3]->value;
                g_pStaticObjectTemplates[index].variant = i;
                g_pStaticObjectTemplates[index].level = variants;
                g_pStaticObjectTemplates[index].flags |= 8;
                g_pStaticObjectTemplates[index].motion = InitMotionData(File(variants, i * 3 + 7));
                if (!(g_pStaticObjectTemplates[index].flags & 16)) {
                    InitMeshData(g_pStaticObjectTemplates[index].mesh, (LevelFileFields_ *)variants->data[5 + i * 3], 0);
                    if (IsSet(variants->data[3]))
                        g_pStaticObjectTemplates[index].mesh.ptr()->EnableLighting(false);
                    if (IsSet(variants->data[4]))
                        g_pStaticObjectTemplates[index].mesh.ptr()->EnableFogging(false);
                }
                index++;
            }
            variants = TLT_FindNextResourceByType((TLTResourceID)35, variants);
        }
        pickups = TLT_FindNextResourceByType((TLTResourceID)20, 0);
        while (pickups) {
            if (pickups->data[0]->value) {
                g_pStaticObjectTemplates[index].id = pickups->data[1]->value;
                g_pStaticObjectTemplates[index].flags = 0;
                g_pStaticObjectTemplates[index].motion = 0;
                g_pStaticObjectTemplates[index].level = pickups;
                g_pStaticObjectTemplates[index].variant = -1;
                InitMeshData(g_pStaticObjectTemplates[index].mesh, (LevelFileFields_ *)pickups->data[0], 0);
                index++;
            }
            pickups = TLT_FindNextResourceByType((TLTResourceID)20, pickups);
        }
    }

    entry = TLT_FindNextResourceByType((TLTResourceID)25, 0);
    m_RecycledThrownObjectFactory.Init(944, entry->data[32]->value, 0.8f);
    entry = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    m_StaticObjectFactory.Init(768, entry->data[51]->value, 0.0f);
    m_ThrownObjectFactory.Init(944, entry->data[55]->value, 0.0f);
    m_AttachObjectFactory.Init(2432, entry->data[52]->value, 0.0f);
    m_HierObjectFactory.Init(2880, entry->data[53]->value, 0.0f);
    m_HierAnimObjectFactory.Init(2976, 1, 0.0f);
    m_TankObjectFactory.Init(5072, entry->data[54]->value, 0.0f);
    qsort(g_pStaticObjectTemplates, g_numTemplates, sizeof(StaticObjectDefinition), CompareStaticObjectDefinitions);
    g_pStaticObjectGrenade = AllocateStaticObject(0xa55dda2d, -1, 0);
    g_pStaticObjectStickGrenade = AllocateStaticObject(0x83674487, -1, 0);
    g_pStaticObjectKnife = AllocateStaticObject(0x7b81b72c, -1, 0);
    g_pStaticObjectWrench = AllocateStaticObject(0x60531a56, -1, 0);
    g_pStaticObjectBazooka = AllocateStaticObject(0x55c5e1cf, -1, 0);
}
