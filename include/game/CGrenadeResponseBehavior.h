// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// Throws back, covers or runs from a live grenade. Type 10.
#ifndef GAME_CGRENADE_RESPONSE_BEHAVIOR_H
#define GAME_CGRENADE_RESPONSE_BEHAVIOR_H
#include "CBehavior.h"
class CSoldierObject;
class CThrownBullet;

class CGrenadeResponseBehavior : public CBehavior {
  public:
    CGrenadeResponseBehavior();
    virtual ~CGrenadeResponseBehavior();
    static void GrenadeAlive(CThrownBullet *);
    static void GrenadeDestroyed(CThrownBullet *);
    static int IsBeingHandled(CThrownBullet *);
    static void UpdateGrenade(CThrownBullet *);
    virtual float GetCurrentHeuristicScore();
    virtual int GetHeuristicUpdateFrequency();
    virtual int UpdateHeuristicScore();
    virtual int StartBehavior();
    virtual void StopBehavior(bool);
    virtual void ReleaseResources();
    virtual int GetCapabilities(ECapability);
    virtual int GetType() { return 10; }
    virtual BSObject *GetScriptObject() { return responseScript; }
    void FinishedResponse(CThrownBullet *);
    static void Initialize();
    static void Shutdown();
    int responseEvent;
    CSoldierObject *soldier;
    BSObject *responseScript; // +0x18; destroyed by ReleaseResources.
    int finished;
    CThrownBullet *grenade;
    int caught; // +0x24; set by BIFunc_CatchGrenade.
    struct GrenadeResponseArgs *args;
    float heuristicScore; // +0x2c
};

#endif
