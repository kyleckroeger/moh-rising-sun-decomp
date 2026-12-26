#ifndef GAME_OBJ_CREATE_DUMMY_H
#define GAME_OBJ_CREATE_DUMMY_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "BSGameObject.h"
#include "../game-containers/TargetTypes.h"

// A stand-in game object that lets the proximity trigger code see a scene node with no script.
class BSGO_Dummy : public BSGO_Basic {
  public:
#ifdef GAME_WHOLE_FILE
    virtual ISceneNode *GetSceneNode() { return (ISceneNode *)sceneNode.GetSubject(); }
    virtual void *GetProximityData() { return proximityData; }
#else
    virtual ISceneNode *GetSceneNode();
    virtual void *GetProximityData();
#endif
    WeakPtr<ISceneNode, 8> sceneNode; // +0x14
    int proximityData[4];             // +0x2c
};
#endif
