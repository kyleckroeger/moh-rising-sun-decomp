// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. CAnimObjectFactory: the definitions and pools of the
// animated object classes. Class, enum tag and method names come from the symbols; member names and enumerators are inferred.
#ifndef GAME_ANIM_OBJECT_FACTORY_H
#define GAME_ANIM_OBJECT_FACTORY_H
#include "GameObjectFactory.h"
#include "DwiFastVec.h"
#include "../game-containers/EALAResource.h"
struct LevelFileContentsStruct_;
class CAnimObjDef; // AnimFactoryDefinition.h
class CAnimObject;
namespace EAGL { class DynamicLoader; }
namespace EALA { namespace Character { class Mesh; } }
enum EObjectClass { AnimClass, SoldierClass, WeaponClass, PlayerClass, BotClass };

class CAnimObjectFactory {
  public:
    CAnimObjectFactory();
    void Init();
    void Reset();
    void Shutdown();
    CAnimObject *AllocateObject(unsigned int, EObjectClass);
    void ReleaseObject(CAnimObject *);
    void AddDynamicLoaderToRelease(EAGL::DynamicLoader *);
    void ReleaseDynamicLoaders();
    void InitAnimObject(LevelFileContentsStruct_ *, int);
    void InitLightAnimObject(LevelFileContentsStruct_ *, int);
    void InitPlayerWeapon(LevelFileContentsStruct_ *, int);
    void LoadSkeleton(LevelFileContentsStruct_ *, CAnimObjDef *);
    void LoadBody(LevelFileContentsStruct_ *, CAnimObjDef *);
    void LoadHead(LevelFileContentsStruct_ *, CAnimObjDef *);
    void LoadTextures(LevelFileContentsStruct_ *, unsigned int, EALA::Resource::Pointer<EALA::Character::Mesh> &);
    void LoadCollisionData(LevelFileContentsStruct_ *, CAnimObjDef *, bool);
    void LoadPlayerWeapon(LevelFileContentsStruct_ *, CAnimObjDef *);

    CAnimObjDef *definitions;     // +0x00
    unsigned int definitionCount; // +0x04
    unsigned char unknown_08[8];
    CGameObjectFactory soldiers, animated, weapons, players; // +0x10
    dwi::fast_vec<EAGL::DynamicLoader *> loaders;            // +0x90; released at the end of Init.
    unsigned char unknown_a8[8];
};
typedef char AnimObjectFactorySizeCheck[sizeof(CAnimObjectFactory) == 0xb0 ? 1 : -1];
extern CAnimObjectFactory g_AnimObjFactory;
#endif
