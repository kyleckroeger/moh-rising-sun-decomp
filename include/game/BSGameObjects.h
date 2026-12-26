// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. The script side of the objects objcreate.cpp creates:
// each class ties a script object to the scene node it drives. Class and method names come from the symbols; member names
// are descriptive.
#ifndef GAME_BS_GAME_OBJECTS_H
#define GAME_BS_GAME_OBJECTS_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "BSGameObject.h"
#include "../game-containers/TargetTypes.h"
class CAnimObject;
class CHierObject;
class CSoldierObject;

class BSGO_Destructable : public BSGO_Basic {
  public:
    void Destroy();
    virtual void *GetScriptData() { return &scriptData; }
    virtual ISceneNode *GetSceneNode() { return (ISceneNode *)target.GetSubject(); }
    virtual void *GetProximityData() { return proximityData; }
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

class BSGO_Anim : public BSGO_Basic {
  public:
    void Destroy();
    virtual void *GetScriptData() { return &scriptData; }
    virtual ISceneNode *GetSceneNode() { return (ISceneNode *)target.GetSubject(); }
    virtual void *GetProximityData() { return proximityData; }
    static void *operator new(unsigned int);
    static void operator delete(void *);
    void *scriptData;               // +0x14; filled by CreateBSObject.
    WeakPtr<CAnimObject, 8> target; // +0x18
    int proximityData[4];           // +0x30
};

class BSGO_Soldier : public BSGO_Basic {
  public:
    void Destroy();
    virtual void *GetScriptData() { return &scriptData; }
    virtual ISceneNode *GetSceneNode() { return (ISceneNode *)target.GetSubject(); }
    virtual void *GetProximityData() { return proximityData; }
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

class BSGO_Tank : public BSGO_Basic {
  public:
    void Destroy();
    virtual void *GetScriptData() { return &scriptData; }
    virtual ISceneNode *GetSceneNode() { return (ISceneNode *)target.GetSubject(); }
    virtual void *GetProximityData() { return proximityData; }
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

class BSGO_Player : public BSGO_Basic {
  public:
    BSGO_Player() : sceneNode(0) {}
    void Destroy();
    virtual void *GetScriptData() { return &scriptData; }
    virtual ISceneNode *GetSceneNode() { return sceneNode; }
    virtual void *GetProximityData() { return proximityData; }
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
