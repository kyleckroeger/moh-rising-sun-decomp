// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// Type 8.
#ifndef GAME_CSWORD_BEHAVIOR_H
#define GAME_CSWORD_BEHAVIOR_H
#include "CBehavior.h"

class CSwordBehavior : public CBehavior {
  public:
    CSwordBehavior();
    virtual ~CSwordBehavior();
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
    int IsSwordDrawn();
    void SetSwordDrawn(bool);
    int swordDrawn; // +0x10
    float heuristicScore; // +0x14
    BSObject *weaponScript; // +0x18
};

#endif
