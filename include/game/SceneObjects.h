// AI-assisted scoped reconstruction from GR8E69; see docs/Script.md.
#ifndef GAME_SCENE_OBJECTS_H
#define GAME_SCENE_OBJECTS_H
#include "SceneNode.h"
#include "AITargeting.h"
#include "StaticObject.h"
#include "AttachableObject.h"
#include "HierObject.h"
#include "TankObject.h"
#include "AnimObject.h"
#include "SoldierObject.h"
#include "CMatrix.h"
#include "CQuaternion.h"
#include "LightVolumeManager.h"
#include "CVector3.h"
struct BSObject;
class IVolume;
class CWeapon;
// Original enum tag; its members are unknown.
enum EPlayerCollisionType { PlayerCollisionTypeUnknown = 0 };
EClsnId GetCollisionIDFromScriptCollisionType(EPlayerCollisionType);
enum EScriptCollisionType { ScriptCollisionTypeUnknown = 0 };
EClsnId GetCollisionIDFromScriptCollisionType(EScriptCollisionType, ETeam);

class CBullet;
class CLight;
class CCollision;
class CStaticMesh;
// Inline in the original: the soldier's current weapon slot as a scene node.
inline ISceneNode *CurrentWeaponNode(CSoldierObject *soldier) { return (ISceneNode *)soldier->weapons[soldier->currentWeaponSlot]; }

class TriggerObject;
unsigned int AssetCRC(char *);
int *CreateRootHierObject(TriggerObject *, int, int, int);
void CreateSubHierObject(CHierObject *, int, int, unsigned int, int, int);
void CreateSubHierAnimObject(CHierObject *, int, int, unsigned int, int, int, int);
int *CreateObject(TriggerObject *, int, int, int, void *);

// Scoped view of a bounding volume; only the centre at +0x40 is read.
struct BoundingVolumeView {
    unsigned char unknown_0[0x40];
    CVector3 center;
};
// Static creators; the returned nodes are used through the scene-node tables.
// Projector.h supplies the fuller view to the attachment unit.
#ifndef GAME_PROJECTOR_H
class CProjector {
  public:
    static IMovingSceneNode *Create(unsigned int, bool);
    static void InitClass(CScene *);
    static void ShutdownClass();
};
#endif
#include "Glare.h"

#include "AnimShape.h"

#include "DecalManager.h"

#include "Color.h"

#include "Fader.h"

// Static motion-blur control.
#include "MotionBlur.h"

#endif
