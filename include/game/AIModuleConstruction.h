// AI-assisted GR8E69 module lifetimes. See docs/Behaviors.md.
// Scoped views of the prefixes embedded in CAIObject and CAISoldierObject.
#ifndef GAME_AI_MODULE_CONSTRUCTION_H
#define GAME_AI_MODULE_CONSTRUCTION_H
#pragma interface
#include "AIAim.h"

class ISceneNode;
class CAIObject;
class CAISoldierObject;
class CSoldierObject;
class BSObject;

namespace AI {
void Log(CAIObject *, char *, ...);
}

class CAIModule {
  public:
    virtual ~CAIModule() {}
};

class CAIPhysics : public CAIModule {
  public:
    CAIPhysics();
    virtual ~CAIPhysics();
    unsigned char unknown_04[12];
    CVector3 position;
    CVector3 angles, axis0, axis1, axis2;
    float movementLength;
    unsigned char unknown_64[12];
    CVector3 displacement;
};

class CAISnap : public CAIModule {
  public:
    CAISnap();
    virtual ~CAISnap();
    void SetPhysics(CAIPhysics *movement) { physics = movement; }
    CSoldierObject *soldier;
    CAIPhysics *physics;
    int unknown_0c;
    CVector3 position;
    float angle;
    int useAngle, active;
    unsigned char unknown_2c[4];
};

class CAIActivityZone : public CAIModule {
  public:
    CAIActivityZone();
    virtual ~CAIActivityZone();
    int mode;
    unsigned char unknown_08[8];
    CVector3 point;
    ISceneNode *node;
    float radius;
    unsigned char unknown_28[8];
};

class CAITargeting : public CAIModule {
  public:
    CAITargeting(CAIPhysics *, CAIObjectParameters *, ISceneNode *);
    virtual ~CAITargeting();
    void SetTarget(CAIObject *);
    unsigned char storage[0x110 - 4];
};

class IAILocomotionMethod : public CAIModule {
  public:
    virtual int GetWalkType() = 0;
    virtual void StopWalk() = 0;
};

class CAILocomotion : public CAIModule {
  public:
    CAILocomotion(CAIPhysics *, CAITargeting *, BSObject *);
    virtual ~CAILocomotion();
    void RegisterWalkType(IAILocomotionMethod *);
    CAIPhysics *physics;
    CAITargeting *targeting;
    BSObject *object;
    CVector3 objectivePosition, arbitraryPosition;
    unsigned char unknown_30[12];
    int walkType;
    float updateTime;
    int field_44;
    IAILocomotionMethod *methods[5];
    unsigned char unknown_5c[4];
    CVector3 teleportPosition;
    int teleportPending;
    unsigned char unknown_74[12];
};

class CAreaSearchNodeList {
  public:
    CAreaSearchNodeList();
    ~CAreaSearchNodeList();
    unsigned char storage[12];
};

#include "AIAreaPathConstruction.h"

class CAISplinePathTraversal {
  public:
    CAISplinePathTraversal();
    ~CAISplinePathTraversal();
    unsigned char storage[48];
};

#include "AISplineModuleConstruction.h"

class CAITactics : public CAIModule {
  public:
    CAITactics(CAIPhysics *, CAITargeting *, CAIObject *);
    virtual ~CAITactics();
    CAIPhysics *physics;
    CAITargeting *targeting;
    CAIObject *owner;
};

class CAIThreatEvaluation : public CAIModule {
  public:
    CAIThreatEvaluation(CAISoldierObject *, CAIPhysics *, BSObject *);
    virtual ~CAIThreatEvaluation();
    unsigned char storage[0x3e0 - 4];
};

#endif
