#ifndef GAME_OBJ_CREATE_TANK_H
#define GAME_OBJ_CREATE_TANK_H
#pragma interface
#include "BSGameObject.h"
#include "../game-containers/TargetTypes.h"

class CHierObject;
class BSGO_Tank : public BSGO_Basic {
  public:
    void Destroy();
    virtual void *GetScriptData();
    virtual ISceneNode *GetSceneNode();
    virtual void *GetProximityData();
    static void *operator new(unsigned int);
    static void operator delete(void *);
    struct {
        float hitPoints;
        void *scriptState;
        unsigned char unknown_1c[0xe4 - 0x1c];
    } scriptData;
    WeakPtr<CHierObject, 8> target; // +0xe4
    int proximityData[4];           // +0xfc
};
#endif
