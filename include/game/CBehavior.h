// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#ifndef GAME_CBEHAVIOR_H
#define GAME_CBEHAVIOR_H
class CAIObject;
class BSObject;

// Original enum tags. Behavior selectors match each behavior class's GetType
// return; all member names are descriptive.
enum EBehaviorType {
    BehaviorTypeBuddyLead = 1, BehaviorTypeBuddyFollow = 2, BehaviorTypeMountedMachineGun = 3,
    BehaviorTypeCoverpoint = 4, BehaviorTypeScripted = 5, BehaviorTypePistol = 6, BehaviorTypeSword = 8,
    BehaviorTypeGrenadeResponse = 10
};
enum EAIHighLevelState { AIHighLevelStateUnknown = 0 };
// Selector names are descriptive: only their values are known.
enum ECapability { Capability0 = 0, Capability1, Capability2, Capability3, Capability4, Capability5, Capability6, Capability7,
                   Capability10 = 10 };
enum ECollisionTestDirection { CollisionTestDirectionUnknown = 0 };
// The behavior base class: its table pointer follows its data, at +0xc. Method names
// come from the symbol table; member names and the pure slots' return types are inferred.
class CBehavior {
  public:
    CAIObject *aiObject; // +0x00; cleared here and set by the owner.
    int framesSinceUpdate; // +0x04; accumulated by Update.
    int enabled; // +0x08
    CBehavior();
    virtual ~CBehavior();
    virtual float GetCurrentHeuristicScore() = 0;
    virtual int GetHeuristicUpdateFrequency() = 0;
    virtual int UpdateHeuristicScore() = 0;
    virtual int StartBehavior() = 0;
    virtual void StopBehavior(bool) = 0;
    virtual void ReleaseResources();
    virtual int GetCapabilities(ECapability) = 0;
    virtual int GetType();
    virtual unsigned int GetCRC();
    virtual void Enable();
    virtual void Disable();
    virtual BSObject *GetScriptObject();
    int Update(int, bool);
};

#endif
