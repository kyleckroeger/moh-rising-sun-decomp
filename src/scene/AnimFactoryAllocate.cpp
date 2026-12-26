// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "AnimFactoryDefinition.h"
#include "SceneNode.h"
#include "Sphere.h"
#include <stdlib.h>

namespace EALA {
namespace Character {
class Skeleton {
  public:
    void Bind(Resource::Pointer<SkeletonData>);
};
}
}

using EALA::Character::Skeleton;

void *GetBotMem();
extern int g_NumBotsCreated;
CVolSphere *AllocateSphereVolume();

class FactoryAnimInterface : public IMovingSceneNode {
  public:
    virtual void Init();
};
class SkeletonOwner {
  public:
    virtual void unknown1();
    virtual Skeleton *GetSkeleton();
};

// Scoped views used by the pool constructors and subsequent bindings.
struct AnimObjectHead {
    unsigned char unknown_00[0x38];
    unsigned char owner[4]; // The interface at +0x38 supplies the skeleton.
};
class CAnimObject : public AnimObjectHead, public IGameObject {
  public:
    virtual ~CAnimObject();
    static void *operator new(unsigned int, void *storage) { return storage; }
    CAnimObject();
    void BindMesh(Resource::Pointer<Mesh>);
    void BindLocationCollision(CollisionData *);
    void SetLocalBoundingVolume(ISceneNode::EVolumeType, IVolume *);
    void SetWorldBoundingVolume(ISceneNode::EVolumeType, IVolume *);
    unsigned char unknown_44[0x4c - 0x44];
    float scale;
    int alwaysVisible;
};
class CSoldierObject : public CAnimObject {
  public:
    CSoldierObject();
    virtual ~CSoldierObject();
    void BindHeadMesh(Resource::Pointer<Mesh>);
    int AttachMesh(CStaticMesh *, char *, int);
    void SetHelmetOffset(const CVector3 &);
    unsigned char unknown_54[0xf74 - 0x54];
    int field_f74;
    unsigned char unknown_f78[0x1054 - 0xf78];
    int field_1054;
    int helmetChance;
    float helmetDamageScale;
    unsigned char unknown_1060[0x1080 - 0x1060];
    int field_1080;
};
class CPlayerWeaponObject : public CAnimObject {
  public:
    CPlayerWeaponObject();
    virtual ~CPlayerWeaponObject();
    void InitProperties(LevelFileContentsStruct_ *);
};
class CAnimatedPlayer : public CSoldierObject {
  public:
    CAnimatedPlayer();
    virtual ~CAnimatedPlayer();
};
class CBotObject : public CSoldierObject {
  public:
    CBotObject();
    virtual ~CBotObject();
};

int CompareObjectDefinitions(const void *, const void *);

CAnimObject *CAnimObjectFactory::AllocateObject(unsigned int id, EObjectClass kind) {
    if (id == 0xa55dda2d || id == 0x9d4e6449 || id == 0x83674487)
        return 0;
    CAnimObjDef key;
    key.id = id;
    CAnimObjDef *def = (CAnimObjDef *)bsearch(&key, definitions, definitionCount,
                                                            sizeof(CAnimObjDef), CompareObjectDefinitions);
    if (!def)
        return 0;
    CAnimObject *object = 0;
    // As in the original, the caller must pass a supported class.
    switch (kind) {
    case AnimClass: {
        CAnimObject *anim = 0;
        if (!animated.AllocateGameObject(anim))
            return 0;
        object = anim;
        break;
    }
    case SoldierClass: {
        CSoldierObject *soldier = 0;
        if (!soldiers.AllocateGameObject(soldier))
            return 0;
        object = soldier;
        break;
    }
    case BotClass:
        object = new (GetBotMem()) CBotObject;
        g_NumBotsCreated++;
        break;
    case PlayerClass: {
        CAnimatedPlayer *player = 0;
        if (!players.AllocateGameObject(player))
            return 0;
        object = player;
        break;
    }
    case WeaponClass: {
        CPlayerWeaponObject *weapon = 0;
        if (!weapons.AllocateGameObject(weapon))
            return 0;
        weapon->InitProperties(def->contents);
        object = weapon;
        break;
    }
    }
    if (def->skeleton.IsValid())
        ((SkeletonOwner *)object->owner)->GetSkeleton()->Bind(def->skeleton);
    ((FactoryAnimInterface *)object)->Init();
    object->BindMesh(def->body);
    object->BindLocationCollision(def->collision);
    object->scale = def->scale;
    object->alwaysVisible = def->visible;
    if (kind == SoldierClass || kind == BotClass) {
        CSoldierObject *soldier = (CSoldierObject *)object;
        soldier->field_f74 = def->value20;
        soldier->BindHeadMesh(def->head);
        soldier->AttachMesh(def->helmet, "head", 0);
        soldier->SetHelmetOffset(def->offset);
        if (def->contents->data[15]->value) {
            soldier->helmetDamageScale = def->contents->data[17]->value * 0.01f;
            soldier->helmetChance = def->contents->data[18]->value;
            soldier->field_1054 = def->contents->data[16]->value;
        }
        soldier->field_1080 = !def->contents->data[19]->value;
    }
    if (kind == PlayerClass) {
        CAnimatedPlayer *player = (CAnimatedPlayer *)object;
        player->field_f74 = def->value20;
        player->BindHeadMesh(def->head);
        player->AttachMesh(def->helmet, "head", 0);
        player->SetHelmetOffset(def->offset);
    } else if (kind == AnimClass) {
        if (def->radius != 0.0f) {
            ((ISceneNode *)object)->SetCollisionId((EClsnId)26);
            CVolSphere *sphere = AllocateSphereVolume();
            sphere->SetRadius(def->radius);
            CVector3 center(0.0f, def->y, def->z);
            sphere->center = center;
            object->SetLocalBoundingVolume((ISceneNode::EVolumeType)0, sphere);
            object->SetWorldBoundingVolume((ISceneNode::EVolumeType)0, AllocateSphereVolume());
        } else {
            ((ISceneNode *)object)->SetCollisionId((EClsnId)-1);
        }
    }
    DebugMsg("*** Animation Object Factory Allocation, type: %d, addr: 0x%08x\n", kind, object);
    return object;
}
