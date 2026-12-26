// AI-assisted scoped reconstruction from GR8E69; see docs/Bullets.md. The blast a thrown bullet or a script sets off,
// and the hit record passed to scripts.
#ifndef GAME_EXPLOSION_H
#define GAME_EXPLOSION_H
#pragma interface
#include "Bullet.h"
#include "Sphere.h"

// Scoped view of the hit record passed to the damage built-in.
struct ScriptHitInfo {
    int unknown_0;
    float damage;                  // +0x4
    int unknown_8;
    EScriptBulletType bulletType;  // +0xc
    int location;                  // +0x10
};

// Stack-constructed blast; its constructor writes through +0x44. Slot reuse in
// CThrownBullet::CommitUpdate establishes the 0x50-byte extent; see docs/Bullets.md.
class CExplosion : public dwi::IVisitor<ISceneNode> {
  public:
    unsigned char unknown_4[0x10 - 4];
    CVolSphere sphere;           // +0x10
    float strength;              // +0x30; scales the noise. Name inferred.
    float damage;                // +0x34
    EScriptBulletType bulletType; // +0x38
    ISceneNode *source;          // +0x3c
    bool heightCheck;            // +0x40; name inferred.
    bool field_44;               // +0x44
    unsigned char unknown_48[8];
    CExplosion(CScene &, const CVector3 &, float, float, float, EScriptBulletType, ISceneNode *, bool, bool);
    virtual ~CExplosion();
    virtual bool Visit(ISceneNode &);
    bool TestRay(const CVector3 &, const CVector3 &, const CVector3 &, const CMatrix &);
    bool CheckForObstructions(ISceneNode &);
    bool ShouldHeightCheckBeFlipped(ISceneNode &);
};
#endif
