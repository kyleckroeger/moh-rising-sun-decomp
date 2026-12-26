// AI-assisted reconstruction from GR8E69. See docs/Targeting.md.
#ifndef GAME_AI_AIM_H
#define GAME_AI_AIM_H
#include "CVector3.h"

class CAIObjectParameters {
  public:
    CAIObjectParameters();
    ~CAIObjectParameters();
    float reactionDelay; // +0x00; the trigger's "ReactionDelay" times 0.1.
    float accuracyNear;  // +0x04; set per accuracy level by BIFunc_SetAccuracy.
    float trackingDelay; // +0x08; from the trigger's "TrackingDelay" selector.
    float accuracyFar;   // +0x0c
    unsigned char unknown10[0x18 - 0x10];
    float hearingRadius; // +0x18; set by BIFunc_AISetHearingRadius.
};

class CAILaggedVector {
  public:
    void Init(float, float);
    void Reset(const CVector3 &, const CVector3 &);
    void Update(const CVector3 &, const CVector3 &, float);
    CVector3 value;   // +0x00
    CVector3 target;  // +0x10
    float rate;       // +0x20
    float lag;        // +0x24
};

#endif
