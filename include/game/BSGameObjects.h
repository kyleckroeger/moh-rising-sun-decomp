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
    // What the soldier's script reads and writes. CreateGerman fills part of it; names are inferred from use.
    struct ScriptData {
        float hitPoints;       // +0x14
        void *scriptState;     // +0x18; filled by CreateBSObject.
        unsigned char unknown_1c[0x30 - 0x1c];
        int canEvade;          // +0x30; the dodge and back-away values are 0 without it.
        unsigned char unknown_34[0x3c - 0x34];
        int value3c;           // +0x3c; saved with the soldier.
        int hasGag;            // +0x40; the saved gag, its type and its place are only used while this is set.
        int gag;               // +0x44
        int gagType;           // +0x48
        int value4c;           // +0x4c; set after a save is loaded.
        int value50;           // +0x50; saved with the gag.
        unsigned char unknown_54[0x58 - 0x54];
        int dodgeLevel;        // +0x58; 0, 1 and 2 give a 33, 66 and 99 percent chance.
        unsigned char unknown_5c[0x78 - 0x5c];
        int weaponAction;      // +0x78; 2 means bolt action.
        unsigned char unknown_7c[0xc8 - 0x7c];
        int needToReload;      // +0xc8
        float storedTurnAngle; // +0xcc
        unsigned char unknown_d0[0xe4 - 0xd0];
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
