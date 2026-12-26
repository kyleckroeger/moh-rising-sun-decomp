// AI-assisted scoped reconstruction from GR8E69; see docs/Bullets.md.
#ifndef GAME_THROWN_H
#define GAME_THROWN_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "CVector3.h"
#include "ObjCreateDummy.h"
#include "SceneObjects.h"
#include "Volume.h"
// The properties chain behind CThrownObject +0x350.
struct ThrownProperties {
    unsigned char unknown_0[8];
    float value;
};
struct ThrownIntegerProperty {
    unsigned char unknown_0[8];
    int value;
};
struct ThrownDefinitionData {
    unsigned char unknown_0[60];
    ThrownProperties *friction;     // +60
    ThrownProperties *restitution;  // +64
    ThrownProperties *minRollSpeed; // +68; Draw's speed threshold.
    ThrownIntegerProperty *recycled; // +72; name inferred from Frontline.
    unsigned char unknown_4c[4];
    ThrownIntegerProperty *lifetime; // +80
    ThrownProperties *impulseScale; // +84; HandleBulletCollision's scale.
};
struct ThrownDefinition {
    unsigned char unknown_0[8];
    ThrownDefinitionData *data;
};
class CThrownObject : public CStaticObject {
  public:
    CThrownObject();
    virtual void MarkForDestruction(int);
    virtual ~CThrownObject();
    virtual void Destroy();
    virtual void BeginUpdate(float);
    virtual void AttemptUpdate(float);
    virtual void UpdateCollisionVolumes();
    virtual void OnCollision(const CCollision &);
    virtual int Constrain(float);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext &);
    virtual void HandleBulletCollision(CBullet *, const CCollision &);
    virtual void Init();
    virtual int GetObjectType() const;
    virtual void TranslateFromScript(const CVector3 &, const CVector3 &, EBSEventEnum);
    virtual void RotateFromScript(const CVector3 &, const CVector3 &, EBSEventEnum);
    virtual void ScaleFromScript(float, float, EBSEventEnum);
    virtual CThrownObject *AsThrownObject();
    virtual void CleanUp(); // Slot 105.
    virtual void IGO_Recycle();
    void SetVelocity(CVector3 &);
    void AddVelocity(CVector3 &);
    void LimitSpeed();

    unsigned char unknown_2f0[0x300 - sizeof(CStaticObject)];
    float lifetime;        // +0x300; name from Frontline.
    unsigned char unknown_304[0x310 - 0x304];
    CVector3 lastVelocity; // +0x310
    CVector3 field_320;    // +0x320; cleared by AttemptUpdate.
    CVector3 stepVelocity; // +0x330; velocity times the time step.
    CQuaternion rollOrientation; // +0x340; turned by Draw. Name inferred.
    ThrownDefinition *definition; // +0x350; the definition fields used by Init, Draw and HandleBulletCollision.
    int pendingSound;      // +0x354; the low halfword is the impact sound. Name from Frontline.
    BSGO_Dummy scriptNode; // +0x358
    union {
        unsigned int thrownFlags; // +0x394
        struct {
            unsigned int inContact : 1;   // Bit 31; names inferred from Frontline.
            unsigned int touched : 1;     // Bit 30.
            unsigned int touched2 : 1;    // Bit 29.
            unsigned int unknown_28 : 1;
            unsigned int deleted : 1;     // Bit 27.
            unsigned int marked : 1;      // Bit 26; set once marked for destruction.
            unsigned int unknown_low : 26;
        } bits;
    };
    int state;             // +0x398; -1 is thrown, 2 is landed (Frontline's reading).
    int impactSound;       // +0x39c
    int drawArgument;      // +0x3a0; copied to the draw context around the mesh draw.
};
// The factory allocates 0x3b0 bytes, this size rounded up to 16.
typedef char ThrownObjectSizeCheck[sizeof(CThrownObject) == 0x3a4 ? 1 : -1];
#endif
