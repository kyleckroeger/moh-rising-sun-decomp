// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
// Mesh fields follow StaticFactoryLookup.cpp and its Medal of Honor: Frontline reference.
#include "ObjCreate.h"
#include "Toilet.h"
#include "FactoryAllocation.h"
#include <stdlib.h>

class CStaticMesh;
struct MotionFrame;
struct MotionData {
    int unknown_0;
    int rate;
    int loop;
    int hasMotion;
    MotionFrame *Frames() { return (MotionFrame *)(this + 1); }
};

// Scoped views of pooled objects. The pool supplies each allocation size.
class CStaticObject {
  public:
    enum { EntryOffset = 0x38 };
    CStaticObject();
    void InitMotionProperties(CStaticMesh *, int, int, int, int, int, MotionFrame *);
    void InitAim(bool, float);
    unsigned char unknown_0[0x2f0];
    int field_2f0;
};
class CTankObject : public CStaticObject {
  public:
    CTankObject();
};
class CHierObject : public CStaticObject {
  public:
    CHierObject();
};
class CHierAnimObject : public CHierObject {
  public:
    CHierAnimObject();
};
class CAttachableObject : public CStaticObject {
  public:
    CAttachableObject();
};
class CThrownObject : public CStaticObject {
  public:
    CThrownObject();
    unsigned char unknown_2f4[0x350 - 0x2f4];
    LevelFileContentsStruct_ *definition;
};
void DestroyOldestDumpObject();

class CStaticMesh {
  public:
    unsigned char unknown00[0x18];
    virtual ~CStaticMesh(); // Table pointer at +0x18.
};
// A mesh slot whose type word is negative when empty.
class CAnyStaticMesh {
  public:
    int type;
    unsigned char storage[40];
    CStaticMesh *ptr();
    int numFrames() const;
    int ticksPerFrame() const;
    CAnyStaticMesh() { type = -1; }
    ~CAnyStaticMesh() {
        if (ptr())
            ptr()->~CStaticMesh();
        type = -1;
    }
};
// A 112-byte sorted template record. Only the fields below are established.
class StaticObjectDefinition {
  public:
    CAnyStaticMesh mesh;
    int id;           // +0x2c
    int flags;        // +0x30
    MotionData *motion; // +0x34
    LevelFileContentsStruct_ *level; // +0x38
    int field_3c;
    int variant;      // +0x40
    int value44, value48, value4c, value50;
    int value54, value58, value5c, value60;
    int aim;           // +0x64
    float aimValue;    // +0x68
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
};
extern StaticObjectDefinition *g_pStaticObjectTemplates;
extern int g_numTemplates;
extern int g_iMsgVerbosityLevel;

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
        thrown->definition = found->level;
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
                                     found->motion->rate, found->motion->hasMotion, found->motion->Frames());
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
        object->field_2f0 = found->value6c;
    return object;
}
