#ifndef GAME_OBJ_CREATE_DUMMY_H
#define GAME_OBJ_CREATE_DUMMY_H
#include "BSGameObject.h"
#include "../game-containers/TargetTypes.h"

// A stand-in game object that lets the proximity trigger code see a scene node with no script.
class BSGO_Dummy : public BSGO_Basic {
  public:
    virtual ISceneNode *GetSceneNode() { return (ISceneNode *)sceneNode.GetSubject(); }
    virtual void *GetProximityData() { return proximityData; }
    WeakPtr<ISceneNode, 8> sceneNode; // +0x14
    int proximityData[4];             // +0x2c
};
#endif
