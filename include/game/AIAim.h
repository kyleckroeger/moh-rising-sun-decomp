// AI-assisted reconstruction from GR8E69. See docs/Targeting.md.
#ifndef GAME_AI_AIM_H
#define GAME_AI_AIM_H
#include "CVector3.h"

class CAIObjectParameters {
  public:
    CAIObjectParameters();
    ~CAIObjectParameters();
    float value00; // +0x00
    float value04; // +0x04
    float value08; // +0x08
    float value0c; // +0x0c
    unsigned char unknown10[0x18 - 0x10];
    float value18; // +0x18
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
