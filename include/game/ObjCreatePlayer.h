#ifndef GAME_OBJ_CREATE_PLAYER_H
#define GAME_OBJ_CREATE_PLAYER_H
#pragma interface
#include "BSGameObject.h"
#include "../game-containers/TargetTypes.h"

class BSGO_Player : public BSGO_Basic {
  public:
    BSGO_Player(); // Inline body in ObjCreatePlayerInit.h.
    void Destroy();
    virtual void *GetScriptData();
    virtual ISceneNode *GetSceneNode();
    virtual void *GetProximityData();
    struct {
        float hitPoints;
        unsigned char unknown_18[8];
        void *scriptState;
        unsigned char unknown_24[0x38 - 0x24];
    } scriptData;
    ISceneNode *sceneNode;          // +0x38
    int proximityData[4];           // +0x3c
};
#endif
