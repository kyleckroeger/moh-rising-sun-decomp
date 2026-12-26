// AI-assisted scoped reconstruction from GR8E69; see docs/Bullets.md. The blast a thrown bullet or a script sets off.
#ifndef GAME_EXPLOSION_H
#define GAME_EXPLOSION_H
#ifndef GAME_WHOLE_FILE
#pragma interface // A fragment must not emit the class table; whole files follow the first out-of-line virtual.
#endif
#include "Bullet.h"
#include "Sphere.h"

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
#ifdef GAME_WHOLE_FILE
    // Stand-in, as in Impact.h: explosion.cpp's .rodata ends with a 1 that nothing left uses, after the compiler's copies
    // of IVolume's inlines. Probably one more inline of this class that returns a vector; name and body are guesses.
    CVector3 UnknownVector() const { return sphere.center; }
#endif
};
#endif
