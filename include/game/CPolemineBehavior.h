// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// Type 7, as the rifle.
#ifndef GAME_CPOLEMINE_BEHAVIOR_H
#define GAME_CPOLEMINE_BEHAVIOR_H
#include "CBehavior.h"

class CPolemineBehavior : public CBehavior {
  public:
    CPolemineBehavior();
    virtual ~CPolemineBehavior();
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
    float heuristicScore; // +0x10
    BSObject *weaponScript; // +0x14
};

#endif
