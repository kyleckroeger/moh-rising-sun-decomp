// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// Type 9.
#ifndef GAME_CNULL_WEAPON_BEHAVIOR_H
#define GAME_CNULL_WEAPON_BEHAVIOR_H
#include "CBehavior.h"

class CNullWeaponBehavior : public CBehavior {
  public:
    CNullWeaponBehavior();
    virtual ~CNullWeaponBehavior();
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
