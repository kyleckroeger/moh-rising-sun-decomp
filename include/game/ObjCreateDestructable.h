#ifndef GAME_OBJ_CREATE_DESTRUCTABLE_H
#define GAME_OBJ_CREATE_DESTRUCTABLE_H
#pragma interface
#include "BSGameObject.h"
#include "../game-containers/TargetTypes.h"

class BSGO_Destructable : public BSGO_Basic {
  public:
    void Destroy();
    virtual void *GetScriptData();
    virtual ISceneNode *GetSceneNode();
    virtual void *GetProximityData();
    static void *operator new(unsigned int);
    static void operator delete(void *);
    struct {
        float hitPoints;   // +0x14
        int unknown18;
        void *scriptState; // +0x1c
    } scriptData;
    WeakPtr<ISceneNode, 8> target; // +0x20
    int proximityData[4];          // +0x38
};
#endif
