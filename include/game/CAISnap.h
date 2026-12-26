// AI-assisted reconstruction from GR8E69. See docs/Targeting.md.
// Moves a soldier to a script's point on the next update.
#ifndef GAME_CAISNAP_H
#define GAME_CAISNAP_H
#include "CAIModule.h"
#include "CVector3.h"
class CAIPhysics;
class CSoldierObject;

class CAISnap : public CAIModule {
  public:
    CAISnap();
    virtual ~CAISnap();
    CSoldierObject *soldierObject; // +0x04
    CAIPhysics *physics; // +0x08
    unsigned char unknown0c[4];
    CVector3 position; // +0x10
    float angle;       // +0x20
    int useAngle;      // +0x24
    int active;        // +0x28
    unsigned char unknown2c[4];
    void Init();
    void SetPhysics(CAIPhysics *movement) { physics = movement; } // Inline name inferred.
    void Update(float);
};

#endif
