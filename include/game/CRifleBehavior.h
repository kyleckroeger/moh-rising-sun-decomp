// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// Type 7.
#ifndef GAME_CRIFLE_BEHAVIOR_H
#define GAME_CRIFLE_BEHAVIOR_H
#include "CBehavior.h"

class CRifleBehavior : public CBehavior {
  public:
    CRifleBehavior();
    virtual ~CRifleBehavior();
    virtual float GetCurrentHeuristicScore();
    virtual int GetHeuristicUpdateFrequency();
    virtual int UpdateHeuristicScore();
    virtual int StartBehavior();
    virtual void StopBehavior(bool);
    virtual int GetCapabilities(ECapability);
    virtual int GetType();
    virtual unsigned int GetCRC();
    virtual BSObject *GetScriptObject();
    virtual void SetWeaponScript(BSObject *);
    EAIHighLevelState highLevelState; // +0x10; passed with the start and stop events.
    float heuristicScore; // +0x14
    BSObject *weaponScript; // +0x18
};

#endif
