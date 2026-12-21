#ifndef GAME_OBJ_CREATE_SOLDIER_H
#define GAME_OBJ_CREATE_SOLDIER_H
#pragma interface
#include "BSGameObject.h"
#include "../game-containers/TargetTypes.h"

class CSoldierObject;
class BSGO_Soldier : public BSGO_Basic {
  public:
    void Destroy();
    virtual void *GetScriptData();
    virtual ISceneNode *GetSceneNode();
    virtual void *GetProximityData();
    static void *operator new(unsigned int);
    static void operator delete(void *);
    // Script data view: CreateGerman fills these; the fields' meanings are unknown except the first.
    struct {
        float hitPoints;   // +0x14
        void *scriptState; // +0x18; filled by CreateBSObject.
        unsigned char unknown_1c[0x3c - 0x1c];
        int value3c;       // +0x3c
        int value40;       // +0x40
        int value44;       // +0x44
        int value48;       // +0x48
        int value4c;       // +0x4c
        int value50;       // +0x50
        unsigned char unknown_54[0xe4 - 0x54];
    } scriptData;
    WeakPtr<CSoldierObject, 8> target; // +0xe4
    int proximityData[4];              // +0xfc
};
#endif
