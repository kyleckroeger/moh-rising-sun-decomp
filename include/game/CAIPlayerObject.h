// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#ifndef GAME_CAIPLAYER_OBJECT_H
#define GAME_CAIPLAYER_OBJECT_H
#pragma interface
#include "CAIObject.h"

class CAIPlayerObject : public CAIObject {
  public:
    CAIPlayerObject(void *);
    virtual ~CAIPlayerObject();
    void Init();
    void SetInitialStatus();
    void UpdateStatus();
    virtual void *AsAIPlayerObject();
    virtual void PreUpdate();
    virtual void Update(float);
    virtual void UpdateFromGameObject(IMovingSceneNode *);
    virtual bool IsCrouching() const;
    virtual int IsPlayer() const;
    virtual void GetLookDirection(CVector3 &, CVector3 &);
    virtual ISceneNode *GetSceneNode();
    float health;               // +0x730
    float maxHealth;            // +0x734
    ISceneNode *playerNode;     // +0x738; set by CPlayerObject::InitAI.
    float nextFieldOfViewCheck; // +0x73c
};

#endif
