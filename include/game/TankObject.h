// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. CTankObject: a hierarchy with an AI object, weapons and
// weapon slots. Slot order from the original table at 0x802e58b0; member names are descriptive.
#ifndef GAME_TANK_OBJECT_H
#define GAME_TANK_OBJECT_H
#pragma interface // AttachableTankDestructors.cpp emits the table and the weak destructor.
#include "HierObject.h"
#include "AIDoodad.h"
#include "Sphere.h"
class CAITankObject;
class CTankObject : public CHierObject {
  public:
    CTankObject();
    virtual ~CTankObject() {} // The original's copy is weak.
    virtual void BeginUpdate(float);
    virtual void UpdateAI(float);
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext &);
    virtual void HandleBulletCollision(CBullet *, const CCollision &);
    virtual CAIDoodad *GetAIDoodad();
    virtual const CAIDoodad *GetAIDoodad() const;
    virtual CAIObject *GetAIObject();
    virtual CTankObject *AsHierTankObject();
    virtual void CleanUp();
    virtual void InitAI(); // Slot 110.

    void CommonInit();
    void GetLookMatrix(CMatrix &);
    int AddWeapon(int, int);
    void MapWeaponSlot(int, int);
    void FireSubObject(int);

    CAITankDoodad aiDoodad;  // +0xb40
    CAITankObject *aiObject; // +0xb4c
    int lookObject;          // +0xb50; set by BIFunc_HierObjectSetLookObject.
    int pathNodeTimer;       // +0xb54; counts down to the next path-node refresh.
    int weaponSlots[8];      // +0xb58; extent bounded by the next member.
    CWeapon *weapons[3];     // +0xb78; loops in CleanUp and BeginUpdate cover three.
    unsigned char unknown_b84[0xb90 - 0xb84];
    CVolSphere localSphere, worldSphere; // +0xb90
    CVector3 field_bd0, field_be0;
};
typedef char TankObjectSizeCheck[sizeof(CTankObject) == 0xbf0 ? 1 : -1];
#endif
