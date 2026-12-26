// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#ifndef GAME_CAITANK_OBJECT_H
#define GAME_CAITANK_OBJECT_H
#pragma interface
#include "CAIObject.h"

class CAITankObject : public CAIObject {
  public:
    CAITankObject(void *);
    virtual ~CAITankObject();
    void *operator new(unsigned int, void *);
    void operator delete(void *);
    static CAITankObject *FindTank();
    void Init();
    void SetInitialStatus();
    void UpdateStatus();
    virtual CAITankObject *AsAITankObject();
    virtual void PreUpdate();
    virtual void Update(float);
    virtual void UpdateFromGameObject(IMovingSceneNode *);
    virtual void SetupTargetMatchList(aistatus_match *, int);
    virtual int ChooseTarget(float);
    virtual void GetLookDirection(CVector3 &, CVector3 &);
    virtual ISceneNode *GetSceneNode();
    float health;                      // +0x730
    float maxHealth;                   // +0x734
    aistatus_match targetMatchList[4]; // +0x738
    int targetMatchCount;              // +0x768; cleared by the constructor and Init.
    unsigned char unknown76c[4];
    CVector3 points[3];                // +0x770
    ISceneNode *tankNode;              // +0x7a0; the tank scene object.
    unsigned char unknown7a4[12];
};

typedef char AITankSizeCheck[sizeof(CAITankObject) == 1968 ? 1 : -1];

#endif
