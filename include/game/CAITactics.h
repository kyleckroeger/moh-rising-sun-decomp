// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#ifndef GAME_CAITACTICS_H
#define GAME_CAITACTICS_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "CAIModule.h"
#include "CVector3.h"
class CAIPhysics;
class CAITargeting;
class CAIObject;

class CAITactics : public CAIModule {
  public:
    CAITactics(CAIPhysics *, CAITargeting *, CAIObject *);
    int FindTacticalPoint(CVector3 *, float);
    float GetTacticalPositionScore(const CVector3 &, float);
    float AggressionScore(const CVector3 &, float);
    float AlliesScore(const CVector3 &, float);
    float AngleFromTargetScore(const CVector3 &, float);
    CAIPhysics *physics;     // +0x04
    CAITargeting *targeting; // +0x08
    CAIObject *owner;        // +0x0c
};

#endif
