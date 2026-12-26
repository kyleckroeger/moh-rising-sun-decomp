// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. CTankObject: a hierarchy with an AI object, weapons and
// weapon slots. Slot order from the original table at 0x802e58b0; member names are descriptive.
#ifndef GAME_TANK_OBJECT_H
#define GAME_TANK_OBJECT_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "HierObject.h"
#include "AIDoodad.h"
#include "Sphere.h"
class CAITankObject;
class CTankObject : public CHierObject {
  public:
    CTankObject();
    // No destructor is declared: the original's copy is weak in a file that owns the table, so it is the compiler's own.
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
    // The names are inferred, the last two words Frontline's. Tank_object.cpp emits every inline member of the class, and
    // its constants hold four 1.0f there; copying a vector stores one. CAITankObject::Update and
    // BIFunc_HierObjectGetAimAngle use these.
    void SetAimTarget(const CVector3 &target) { aimTarget = target; }
    void SetAltAimTarget(const CVector3 &target) { altAimTarget = target; }
    void GetAimTarget(CVector3 &target) const { target = aimTarget; }
    void GetAltAimTarget(CVector3 &target) const { target = altAimTarget; }

    CAITankDoodad aiDoodad;  // +0xb40
    CAITankObject *aiObject; // +0xb4c
    int lookObject;          // +0xb50; set by BIFunc_HierObjectSetLookObject.
    int pathNodeTimer;       // +0xb54; counts down to the next path-node refresh.
    int weaponSlots[8];      // +0xb58; extent bounded by the next member.
    CWeapon *weapons[3];     // +0xb78; loops in CleanUp and BeginUpdate cover three.
    unsigned char unknown_b84[0xb90 - 0xb84];
    CVolSphere localSphere, worldSphere; // +0xb90
    CVector3 aimTarget;    // +0xbd0
    CVector3 altAimTarget; // +0xbe0
};
typedef char TankObjectSizeCheck[sizeof(CTankObject) == 0xbf0 ? 1 : -1];
#endif
