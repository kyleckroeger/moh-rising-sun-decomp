#ifndef GAME_OBJ_CREATE_ANIM_H
#define GAME_OBJ_CREATE_ANIM_H
#pragma interface
#include "BSGameObject.h"
#include "../game-containers/TargetTypes.h"

class CAnimObject;
class BSGO_Anim : public BSGO_Basic {
  public:
    void Destroy();
    virtual void *GetScriptData();
    virtual ISceneNode *GetSceneNode();
    virtual void *GetProximityData();
    static void *operator new(unsigned int);
    static void operator delete(void *);
    void *scriptData;               // +0x14; filled by CreateBSObject.
    WeakPtr<CAnimObject, 8> target; // +0x18
    int proximityData[4];           // +0x30
};
#endif
