// AI-assisted reconstruction from GR8E69 staticobjfactory.cpp, with Medal of Honor: Frontline as a semantic reference. See docs/SceneObjects.md.
#include "profile.h"
#include <map>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "DwiContainers.h"
#include "Sphere.h"
#include "VolFrustum.h"
#include "SoldierHands.h"
#include "ObjCreate.h"
#include "StaticObjectFactory.h"
#include "AnyStaticMesh.h"
#include "PlacementNew.h"
#include "SceneObjects.h"
#include "Thrown.h"
#include "Toilet.h"
#include "Endian.h"
#include "DwiNew.h"
#include <stdlib.h>

extern "C" void VMStoreAllPages();
void *TLT_LoadFromMVDBigFile(const char *, int *, bool *);
void *TLT_LoadFromRepository(const char *, int *, bool *);
void DestroyOldestDumpObject();
extern int g_iMsgVerbosityLevel;
extern int g_bInMultiplayerMode;
inline void *operator new[](unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }

// A 112-byte template record, sorted by id and variant. The type name comes from no symbol; member names are inferred.
class StaticObjectDefinition {
  public:
    CAnyStaticMesh mesh;
    int id;                           // +0x2c
    int flags;                        // +0x30
    MotionData *motion;               // +0x34
    LevelFileContentsStruct_ *level;  // +0x38
    LevelFileContentsStruct_ *helmet; // +0x3c
    int variant;                      // +0x40
    int value44, value48, value4c, value50;
    int value54, value58, value5c, value60;
    int aim;        // +0x64
    float aimValue; // +0x68
    int value6c;
};
// The level file's mesh fields: a frame count and that many file names.
struct LevelFileFields_ {
    int unknown00;
    int frameCount;       // +0x04
    const char *files[1]; // +0x08; extent is frameCount.
};

void CAnyStaticMesh::InitMesh(void *data, bool load) {
    type = 0;
    CStaticMesh *mesh = (CStaticMesh *)storage;
    if (mesh)
        new (mesh) CStaticMesh;
    mesh->Init(data, load);
}

void CAnyStaticMesh::InitAnim(int frameCount, int ticks) {
    type = 2;
    CStaticAnimMesh *mesh = (CStaticAnimMesh *)storage;
    if (mesh)
        new (mesh) CStaticAnimMesh;
    mesh->Init(frameCount, ticks);
}

void CAnyStaticMesh::InitFrame(int frame, void *data, bool load) { ((CStaticAnimMesh *)storage)->Init(frame, data, load); }

int CAnyStaticMesh::numFrames() const {
    if (type >= 0 && (type & 2))
        return ((const CStaticAnimMesh *)storage)->GetNumFrames();
    return 0;
}

int CAnyStaticMesh::ticksPerFrame() const {
    if (type >= 0 && (type & 2))
        return ((const CStaticAnimMesh *)storage)->GetTicksPerFrame();
    return 0;
}

CStaticObject *g_pStaticObjectGrenade = 0;
CStaticObject *g_pStaticObjectBazooka = 0;
CStaticObject *g_pStaticObjectStickGrenade = 0;
CStaticObject *g_pStaticObjectKnife = 0;
CStaticObject *g_pStaticObjectWrench = 0;
static StaticObjectDefinition *g_pStaticObjectTemplates = 0;
static int g_numTemplates = 0;
CGameObjectFactory CStaticObjectFactory::m_StaticObjectFactory;
CGameObjectFactory CStaticObjectFactory::m_ThrownObjectFactory;
CGameObjectFactory CStaticObjectFactory::m_RecycledThrownObjectFactory;
CGameObjectFactory CStaticObjectFactory::m_AttachObjectFactory;
CGameObjectFactory CStaticObjectFactory::m_HierObjectFactory;
CGameObjectFactory CStaticObjectFactory::m_HierAnimObjectFactory;
CGameObjectFactory CStaticObjectFactory::m_TankObjectFactory;

static int CompareStaticObjectDefinitions(const void *lhs, const void *rhs) {
    const StaticObjectDefinition *a = (const StaticObjectDefinition *)lhs;
    const StaticObjectDefinition *b = (const StaticObjectDefinition *)rhs;
    if (a->id < b->id)
        return -1;
    if (a->id > b->id)
        return 1;
    if (a->variant < b->variant)
        return -1;
    if (a->variant > b->variant)
        return 1;
    return 0;
}

CStaticObject *CStaticObjectFactory::AllocateStaticObject(int id, int variant, PickupInfo *pickup) {
    StaticObjectDefinition key;
    key.id = id;
    key.variant = variant;
    StaticObjectDefinition *found = (StaticObjectDefinition *)bsearch(&key, g_pStaticObjectTemplates, g_numTemplates,
                                                                      sizeof(StaticObjectDefinition), CompareStaticObjectDefinitions);
    if (!found) {
        if (variant > 0)
            DebugMsg("Error:  objectNum %d of Static Object 0x%x not loaded.  Defaulting to CRATE\n", variant, id);
        DebugMsg("WARNING: Static Object 0x%x not loaded.  Defaulting to CRATE\n", id);
        key.id = 0x27d935a1;
        key.variant = -1;
        found = (StaticObjectDefinition *)bsearch(&key, g_pStaticObjectTemplates, g_numTemplates,
                                                  sizeof(StaticObjectDefinition), CompareStaticObjectDefinitions);
    }
    CStaticObject *object;
    if (found->flags & 8) {
        if (variant == 0 && found->level->data[2]->value) {
            CTankObject *tank = 0;
            if (!m_TankObjectFactory.AllocateGameObject(tank))
                return 0;
            object = tank;
            if (g_iMsgVerbosityLevel > 0)
                DebugMsg("Allocated tank object CRC: %x, obj num %d, returned %p <<<a AIObj %x,%p>>>\n", id, variant, object, id, object);
        } else {
            if (found->flags & 16) {
                CHierAnimObject *anim = 0;
                if (!m_HierAnimObjectFactory.AllocateGameObject(anim))
                    return 0;
                object = anim;
            } else {
                CHierObject *hier = 0;
                if (!m_HierObjectFactory.AllocateGameObject(hier))
                    return 0;
                object = hier;
            }
            if (g_iMsgVerbosityLevel > 0)
                DebugMsg("Allocated hier object CRC: %x, obj num %d, returned %p <<<a Hier %x,%p>>>\n", id, variant, object, id, object);
        }
    } else if (found->flags & 1) {
        CAttachableObject *attach = 0;
        if (!m_AttachObjectFactory.AllocateGameObject(attach))
            return 0;
        object = attach;
        if (g_iMsgVerbosityLevel > 0)
            DebugMsg("Allocated attachable object CRC: %x, obj num %d, returned %p <<<a Attach %x,%p>>>\n", id, variant, object, id, object);
    } else if (found->flags & 4) {
        CThrownObject *thrown = 0;
        if (found->level->data[18]->value) {
            if (!m_ThrownObjectFactory.AllocateGameObject(thrown))
                return 0;
        } else {
            if (!m_RecycledThrownObjectFactory.AllocateGameObject(thrown))
                return 0;
        }
        thrown->definition = (ThrownDefinition *)found->level;
        object = thrown;
        if (g_iMsgVerbosityLevel > 0)
            DebugMsg("Allocating thrown object CRC: %x, obj num %d, returned %x <<<a Thrown %x,%x>>>\n", id, variant, object, id, object);
    } else {
        CStaticObject *normal = 0;
        if (!m_StaticObjectFactory.AllocateGameObject(normal)) {
            DestroyOldestDumpObject();
            if (!m_StaticObjectFactory.AllocateGameObject(normal))
                return 0;
        }
        object = normal;
        if (g_iMsgVerbosityLevel > 0)
            DebugMsg("Allocating static object CRC: %x, obj num %d, returned %x <<<a Normal %x,%x>>>\n", id, variant, object, id, object);
    }
    if (found->motion) {
        object->InitMotionProperties(found->mesh.type >= 0 ? (CStaticMesh *)found->mesh.storage : 0,
                                     found->mesh.numFrames(), found->mesh.ticksPerFrame(), found->motion->loop,
                                     found->motion->rate, found->motion->hasMotion, found->motion->frames);
    } else {
        object->InitMotionProperties(found->mesh.type >= 0 ? (CStaticMesh *)found->mesh.storage : 0,
                                     found->mesh.numFrames(), found->mesh.ticksPerFrame(), 0, 0, 0, 0);
    }
    object->InitAim(found->aim != 0, found->aimValue);
    if (object && pickup) {
        pickup->value04 = found->value44;
        pickup->value00 = found->value48;
        pickup->value14 = found->value4c;
        pickup->value08 = found->value54;
        pickup->value0c = found->value58;
        pickup->value10 = found->value5c != 0;
        pickup->value18 = found->value50;
        pickup->value20 = found->value60;
    }
    if (object)
        object->unknown_2f0 = found->value6c;
    return object;
}

void CStaticObjectFactory::DeallocateStaticObject(CStaticObject *object) {
    if (object) {
        if (g_iMsgVerbosityLevel > 0)
            DebugMsg("Deallocating static object %p <<<d %p, t %d>>>\n", object, object,
                     object->GetObjectType());
        object->IGO_Destroy();
    }
}

CStaticMesh *CStaticObjectFactory::GetStaticMesh(int id, int variant) {
    StaticObjectDefinition key;
    key.id = id;
    key.variant = variant;
    StaticObjectDefinition *found = (StaticObjectDefinition *)bsearch(&key, g_pStaticObjectTemplates, g_numTemplates,
                                                                      sizeof(StaticObjectDefinition), CompareStaticObjectDefinitions);
    if (!found)
        return 0;
    return found->mesh.type >= 0 ? (CStaticMesh *)found->mesh.storage : 0;
}

MotionData *CStaticObjectFactory::GetMotionData(int id, int variant) {
    StaticObjectDefinition key;
    key.id = id;
    key.variant = variant;
    StaticObjectDefinition *found = (StaticObjectDefinition *)bsearch(&key, g_pStaticObjectTemplates, g_numTemplates,
                                                                      sizeof(StaticObjectDefinition), CompareStaticObjectDefinitions);
    if (!found)
        return 0;
    return found->motion;
}

void CStaticObjectFactory::Reset() {
    m_StaticObjectFactory.Reset();
    m_ThrownObjectFactory.Reset();
    m_RecycledThrownObjectFactory.Reset();
    m_AttachObjectFactory.Reset();
    m_HierObjectFactory.Reset();
    m_HierAnimObjectFactory.Reset();
    m_TankObjectFactory.Reset();
    g_pStaticObjectGrenade = AllocateStaticObject(0xa55dda2d, -1, 0);
    g_pStaticObjectStickGrenade = AllocateStaticObject(0x83674487, -1, 0);
    g_pStaticObjectKnife = AllocateStaticObject(0x7b81b72c, -1, 0);
    g_pStaticObjectWrench = AllocateStaticObject(0x60531a56, -1, 0);
    g_pStaticObjectBazooka = AllocateStaticObject(0x55c5e1cf, -1, 0);
}

static inline void SetKeyPosition(MotionFrame *frames, int i, const CVector3 &value) { frames[i].position = value; }
static inline CVector3 KeyPosition(const MotionFrame *frames, int key) { return frames[key].position; }
static inline CQuaternion KeyRotation(const MotionFrame *frames, int key) { return frames[key].rotation; }
static inline void SetKeyRotation(MotionFrame *frames, int key, CQuaternion rotation) {
    frames[key].rotation = rotation;
}

static inline void SetRotation(CQuaternion &rotation, float x, float y, float z, float w) {
    rotation.w = w;
    rotation.x = x;
    rotation.y = y;
    rotation.z = z;
}

static void PatchUpMVDFile(MotionData *data) {
    if (data->hasMotion) {
        CQuaternion rotation;
        SetRotation(rotation, 0.0f, 0.0f, 0.0f, 1.0f);
        CVector3 position(0.0f, 0.0f, 0.0f);
        for (int i = 0; i < data->loop; ++i) {
            position += KeyPosition(data->frames, i);
            rotation = KeyRotation(data->frames, i);
            SetKeyRotation(data->frames, i, rotation);
            data->frames[i].position = position;
        }
    }
}

static inline void SwapPosition(CVector3 &v) {
    ChangeEndian(v.x);
    ChangeEndian(v.y);
    ChangeEndian(v.z);
}

MotionData *InitMotionData(const char *file) {
    if (file && *file) {
        for (const char *p = file; *p; ++p) {
            if (*p == '\\' || *p == '/') {
                file = p + 1;
                p = file;
            }
        }
        int size = 0;
        bool loaded = false;
        MotionData *data = (MotionData *)TLT_LoadFromMVDBigFile(file, &size, &loaded);
        if (!loaded) {
            ChangeEndian(data->hasMotion);
            ChangeEndian(data->loop);
            ChangeEndian(data->rate);
            for (int i = 0; i < data->loop; ++i) {
                CVector3 position;
                CQuaternion rotation;
                position = KeyPosition(data->frames, i);
                rotation = KeyRotation(data->frames, i);
                SwapPosition(position);
                ChangeEndian(rotation.x);
                ChangeEndian(rotation.y);
                ChangeEndian(rotation.z);
                ChangeEndian(rotation.w);
                SetKeyPosition(data->frames, i, position);
                SetKeyRotation(data->frames, i, rotation);
            }
        }
        if (!loaded)
            PatchUpMVDFile(data);
        VMStoreAllPages();
        return data;
    }
    return 0;
}

void *TLT_LoadFromRepository(const char *, int *, bool *);

static void InitMeshData(CAnyStaticMesh &mesh, const LevelFileFields_ *fields, int rate) {
    int size;
    bool cached;
    if (fields->frameCount > 1) {
        mesh.InitAnim(fields->frameCount, rate);
        for (int i = 0; i < fields->frameCount; i++) {
            void *data = TLT_LoadFromRepository(fields->files[i], &size, &cached);
            mesh.InitFrame(i, data, !cached);
        }
    } else {
        void *data = TLT_LoadFromRepository(fields->files[0], &size, &cached);
        mesh.InitMesh(data, !cached);
    }
}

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

void CStaticObjectFactory::Shutdown() {
    m_StaticObjectFactory.Shutdown();
    m_ThrownObjectFactory.Shutdown();
    m_RecycledThrownObjectFactory.Shutdown();
    m_AttachObjectFactory.Shutdown();
    m_HierObjectFactory.Shutdown();
    m_HierAnimObjectFactory.Shutdown();
    m_TankObjectFactory.Shutdown();
    delete[] g_pStaticObjectTemplates;
    g_pStaticObjectTemplates = 0;
    g_numTemplates = 0;
}

bool CStaticObjectFactory::DoesHelmetTypeStopBullets(int type) {
    StaticObjectDefinition key;
    key.id = type;
    key.variant = -1;
    StaticObjectDefinition *found = (StaticObjectDefinition *)bsearch(&key, g_pStaticObjectTemplates, g_numTemplates,
                                                                      sizeof(StaticObjectDefinition), CompareStaticObjectDefinitions);
    if (!found)
        DebugMsg("ERROR: Couldn't find helmet type %d\n", type);
    // The definition data at +60 leads through +8 and +80 to the word that decides this; names unknown.
    return !found->helmet->data[20]->value;
}
