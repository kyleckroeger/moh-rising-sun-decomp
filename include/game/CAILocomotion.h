// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
#ifndef GAME_CAILOCOMOTION_H
#define GAME_CAILOCOMOTION_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "IAILocomotionMethod.h"
#include "CVector3.h"
class CAIPhysics;
class CAITargeting;
class BSObject;

// Script-side vector record; three floats, as copied by SetMovePoint.
struct BS_STRUCT_Vector_struct { float x, y, z; };
// Original enum tags; enumerator names describe observed numeric selectors.
enum EMovePointType { MovePointType3 = 3, MovePointType4 = 4 };
enum AIOBJECT_PATH_WALK_TYPE {
    PathWalkTypeNone = 0,
    PathWalkTypeSpline = 1,
    PathWalkTypeAStar = 2,
    PathWalkTypeArbitrary = 3
};

class CAILocomotion : public CAIModule {
  public:
    CAILocomotion(CAIPhysics *, CAITargeting *, BSObject *);
    CAIPhysics *physics;
    CAITargeting *targeting;
    BSObject *object;
    CVector3 objectivePosition;
    CVector3 arbitraryPosition;
    EMovePointType movePointType;
    float arrivalDistance;
    BS_STRUCT_Vector_struct *scriptPosition;
    int walkType;
    float updateTime;
    int unknown44; // Cleared by the constructor.
    IAILocomotionMethod *methods[5];
    unsigned char unknown5c[4];
    CVector3 teleportPosition;
    int teleportPending; // +0x70
    unsigned char unknown74[12];
    void ClearWalkType() { walkType = 0; } // Inline name inferred from the address form.
    void StartWalkToArbitraryPoint(CVector3 &);
    void RegisterWalkType(IAILocomotionMethod *);
    void StopWalkByType(AIOBJECT_PATH_WALK_TYPE);
    float GetDistanceToArbitraryPoint();
#ifdef GAME_WHOLE_FILE
    CVector3 GetArbitraryPoint() const; // Stand-in; see AILocomotion.cpp.
#endif
    void SetupArbitraryPointUpdate(EMovePointType, BS_STRUCT_Vector_struct *, float);
    void UpdateArbitraryPoint();
    void WalkToArbitraryPoint();
    void CantReachTarget();
    void SetArbitraryWalkMPType(EMovePointType);
    void TeleportTo(const CVector3 &);
    CVector3 &GetCurrentObjectivePosition();
    void GetCurrentObjectivePosition(CVector3 &);
    void StopWalkToArbitraryPoint();
    void ContinueWalkToArbitraryPoint();
};

#endif
