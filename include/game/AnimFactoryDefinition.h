// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#ifndef GAME_ANIM_FACTORY_DEFINITION_H
#define GAME_ANIM_FACTORY_DEFINITION_H
#include "FactoryAllocation.h"
#include "CVector3.h"
#include "Toilet.h"
#include "../game-containers/EALAResource.h"

namespace EALA {
namespace Character {
class Mesh;
class SkeletonData;
class CollisionData;
}
}

using EALA::Resource;
using EALA::Character::Mesh;
using EALA::Character::SkeletonData;
using EALA::Character::CollisionData;

class CAnimObject;
class CStaticMesh;

// One 96-byte search record. Member names and the exposed pool names are inferred.
class CAnimObjDef {
  public:
    int field_00;
    CStaticMesh *helmet;
    unsigned char unknown_08[8];
    CVector3 offset;
    int value20;
    int value24;
    CollisionData *collision;
    float scale;
    int visible;
    unsigned int id;
    float radius, y, z;
    LevelFileContentsStruct_ *contents;
    Resource::Pointer<SkeletonData> skeleton;
    Resource::Pointer<Mesh> body;
    Resource::Pointer<Mesh> head;
    unsigned char unknown_54[12];

    CAnimObjDef() : helmet(0), collision(0), scale(1.0f), contents(0) {}
    ~CAnimObjDef();
};

typedef char AnimDefinitionSizeCheck[sizeof(CAnimObjDef) == 96 ? 1 : -1];

enum EObjectClass { AnimClass, SoldierClass, WeaponClass, PlayerClass, BotClass };

class CAnimObjectFactory {
  public:
    CAnimObjDef *definitions;
    unsigned int definitionCount;
    unsigned char unknown_08[8];
    CGameObjectFactory soldiers, animated, weapons, players;
    void Init();
    void ReleaseDynamicLoaders();
    void InitPlayerWeapon(LevelFileContentsStruct_ *, int);
    void Shutdown();
    void LoadSkeleton(LevelFileContentsStruct_ *, CAnimObjDef *);
    void LoadBody(LevelFileContentsStruct_ *, CAnimObjDef *);
    void LoadHead(LevelFileContentsStruct_ *, CAnimObjDef *);
    void LoadTextures(LevelFileContentsStruct_ *, unsigned int, Resource::Pointer<Mesh> &);
    void LoadCollisionData(LevelFileContentsStruct_ *, CAnimObjDef *, bool);
    void InitAnimObject(LevelFileContentsStruct_ *, int);
    void InitLightAnimObject(LevelFileContentsStruct_ *, int);
    CAnimObject *AllocateObject(unsigned int, EObjectClass);
};

static inline float FactoryValue(TLTResourceEntry *entry) { return *(float *)entry->values; }

#endif
