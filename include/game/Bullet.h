// AI-assisted scoped reconstruction from GR8E69; see docs/Bullets.md.
#ifndef GAME_BULLET_H
#define GAME_BULLET_H
#ifndef GAME_WHOLE_FILE
#pragma interface // A fragment must not emit the class tables; whole files follow the first out-of-line virtual.
#endif
#include "SceneNode.h"
#include "HitByBulletInfo.h"
#include "IGameObject.h"
#include "CMatrix.h"
#include "ParticleRecipe.h"
#include "LightVolumeManager.h"
#include "Fiber.h"
#include "ObjCreateDummy.h"
#include "../game-containers/TargetTypes.h"
class CCollision;
class CProjectileBullet;
class CScreen;
class CThrownBullet;

// Whole files emit their own weak copies; a fragment refers to those of the whole files.
#ifndef GAME_WHOLE_FILE
extern template class WeakPtr<ISceneNode, 12>;
extern template class WeakPtr<CLight, 8>;
#endif

// CBullet's table (0x802e9eb0) follows the IMovingSceneNode slot map and adds slots
// 89-102 in this order. Field names are descriptive; unlisted storage is unknown.
class CBullet : public IMovingSceneNode, public IGameObject {
  public:
    enum EXPLOSION_PARTICLE_TYPE { ExplosionParticleTypeUnknown = 0 };

    CBullet();
    virtual ~CBullet();
    // The factory provides and reclaims the storage.
    static void *operator new(unsigned int, void *storage) { return storage; }
    static void operator delete(void *) {}
    virtual void Draw(CDrawContext &);
    virtual void GetTMLocalToWorld(CMatrix &) const;
    virtual void GetPosition(CVector3 &) const;
    virtual void GetRightward(CVector3 &) const;
    virtual void GetForward(CVector3 &) const;
    virtual unsigned int IsDrawEnabled() const;
    virtual CBullet *AsBullet();
    virtual const CBullet *AsBullet() const;
    // Slots 89-102.
    virtual void Init(bool);
    virtual void Shutdown();
    virtual void GetUp(CVector3 &) const;
    virtual float GetDamage() const;
    virtual int GetScriptBulletType() const;
    virtual ISceneNode *GetFiredBy() const;
    virtual CThrownBullet *AsThrown();
    virtual CProjectileBullet *AsProjectile();
    virtual void GetVelocity(CVector3 &);
    virtual void SetExclusionPair(ISceneNode *);
    virtual void Penetrate(const CCollision &);
    virtual void SetDamage(float);
    virtual void SetBlastRadius(float);
    virtual void SetExplosionParticleSystem(unsigned long, EXPLOSION_PARTICLE_TYPE);

    EClsnId collisionId; // +0x40
    int bulletKind;      // +0x44; 1 for projectile and 2 for thrown bullets, tested by CBulletFactory::DestroyBullet.
    unsigned char unknown_48[0x50 - 0x48];
    CVector3 position;     // +0x50
    CVector3 prevPosition; // +0x60
    CheckedMatrix localToWorld; // +0x70
    float field_b0, field_b4;
} __attribute__((aligned(16))); // So the derived bullets' own members start at +0xc0, and the factory's pools step by 16.

#ifdef GAME_WHOLE_FILE
// Inline in the original: bullet.cpp's constants for these follow those of the base classes' weak copies.
inline unsigned int CBullet::IsDrawEnabled() const { return 1; }
inline void CBullet::GetPosition(CVector3 &v) const { v = localToWorld.GetPos(); }
inline void CBullet::GetRightward(CVector3 &v) const { v = localToWorld.GetRight(); }
inline void CBullet::GetForward(CVector3 &v) const { v = localToWorld.GetFront(); }
inline void CBullet::GetUp(CVector3 &v) const { v = localToWorld.GetUp(); }
inline void CBullet::GetTMLocalToWorld(CMatrix &out) const { out = localToWorld; }
inline CBullet *CBullet::AsBullet() { return this; }
inline const CBullet *CBullet::AsBullet() const { return this; }
inline float CBullet::GetDamage() const { return 0.0f; }
inline int CBullet::GetScriptBulletType() const { return -1; }
inline ISceneNode *CBullet::GetFiredBy() const { return 0; }
inline CThrownBullet *CBullet::AsThrown() { return 0; }
inline CProjectileBullet *CBullet::AsProjectile() { return 0; }
inline void CBullet::GetVelocity(CVector3 &) {}
inline void CBullet::SetExclusionPair(ISceneNode *) {}
inline void CBullet::Penetrate(const CCollision &) {}
inline void CBullet::SetDamage(float) {}
inline void CBullet::SetBlastRadius(float) {}
inline void CBullet::SetExplosionParticleSystem(unsigned long, CBullet::EXPLOSION_PARTICLE_TYPE) {}
#endif

// Scoped record views: only the fields the accessors read are named.
struct ProjectileBulletProperties_struct {
    unsigned int crc;      // +0x00; searched by CBulletFactory::GetBulletByCRC.
    float weight;          // +0x04; returned by CBulletFactory::GetBulletWeight; the speed scale in Init.
    unsigned char unknown_08[39 - 8];
    char name[72 - 39];    // +0x27; the sprite name loaded by LoadBulletGUISprites.
    void *sprite;          // +0x48
    float damage;          // +0x4c
    short lifeFrames;      // +0x50; name from Frontline.
    unsigned char unknown_52[84 - 82];
    float width;           // +0x54; Draw does nothing while it is zero. Name from Frontline.
    float lifeSeconds;     // +0x58
    unsigned char unknown_5c[96 - 92]; // The factory indexes the table in 96-byte steps.
};
struct ThrownBulletProperties_struct {
    unsigned int crc;      // +0x00
    float weight;          // +0x04
    unsigned char unknown_08[39 - 8];
    char name[72 - 39];    // +0x27; the sprite name.
    void *sprite;          // +0x48
    unsigned char unknown_4c[84 - 76];
    float friction;        // +0x54; names from Frontline.
    float bounce;          // +0x58
    float damage;          // +0x5c
    float blastRadius;     // +0x60
    short fuseFrames;      // +0x64; GrenadeCheck subtracts the remaining frame count.
    unsigned char timed;   // +0x66; SetDetonationTime is ignored unless set.
    bool IsTimed() const { return timed != 0; }
    unsigned char unknown_67; // The factory indexes the table in 104-byte steps.
};

enum EProjectileBulletTypes { ProjectileBulletTypeUnknown = 0 };
enum EThrownBulletTypes { ThrownBulletTypeUnknown = 0 };
// Bit 28 (counting from the least significant bit) of the word at +0x10c.
struct ProjectileBulletFlags {
    unsigned int hitPending : 1; // Bit 31: set around HandleBulletCollision; names descriptive.
    unsigned int hit : 1;        // Bit 30
    unsigned int shutDown : 1;   // Bit 29
    unsigned int drawForward : 1;
    unsigned int unknown_low : 28;
};

class CProjectileBullet : public CBullet {
  public:
    CProjectileBullet();
    virtual ~CProjectileBullet();
    CProjectileBullet *nextBullet;                  // +0xc0; the factory helper's list. Descriptive.
    int type;                                       // +0xc4
    ProjectileBulletProperties_struct *properties; // Stored by Init.
    WeakPtr<ISceneNode, 12> owner;                  // +0xcc; returned by GetFiredBy.
    WeakPtr<ISceneNode, 12> excluded;                // +0xe4
    float speed;                                    // +0xfc; scales the direction in GetVelocity.
    float field_100;                                // +0x100; a random offset from Init.
    float life;                                     // +0x104
    float collisionTime;                            // +0x108; taken from a collision.
    ProjectileBulletFlags flags;
    CVolFiber localVolume;                          // +0x110
    CVolFiber worldVolume;                          // +0x160
    IParticleSystem *trail;                         // +0x1b0; deactivated by MarkForDestruction.

    void Init(EProjectileBulletTypes, ProjectileBulletProperties_struct *, const CVector3 &, const CVector3 &, float, EClsnId, float, ISceneNode *, bool);
    virtual void BeginUpdate(float);
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual void Penetrate(const CCollision &);
    virtual void Draw(CDrawContext &);
    static void InitClass(CScreen *);
    static void ShutdownClass();
    static void ExecuteDraw(CDrawContext &, void **);
    virtual int GetScriptBulletType() const;
    virtual void MarkForDestruction(int);
    virtual void Destroy();
    virtual void Shutdown();
    virtual void OnCollision(const CCollision &);
    virtual int IsVisible(CDrawContext &) const;
    virtual void GetVelocity(CVector3 &);
    virtual EClsnId GetCollisionId() const;
    virtual void SetExclusionPair(ISceneNode *);
    virtual void SetDamage(float);

#ifdef GAME_WHOLE_FILE
    virtual IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const { return (IVolume *)&localVolume; }
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const { return (IVolume *)&worldVolume; }
    virtual float GetDamage() const { return properties->damage; }
    virtual ISceneNode *GetFiredBy() const { return owner.Get(); }
    virtual CProjectileBullet *AsProjectile() { return this; }
    virtual void SetDrawForward(bool forward) { flags.drawForward = forward; }
#else
    virtual IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    virtual float GetDamage() const;
    virtual ISceneNode *GetFiredBy() const;
    virtual CProjectileBullet *AsProjectile();
    virtual void SetDrawForward(bool);
#endif
};

class CThrownBullet : public CBullet {
  public:
    virtual void Draw(CDrawContext &);
    void SomebodyCaughtYou();
    virtual void MarkForDestruction(int);
    virtual int GetScriptBulletType() const;
    virtual void AttemptUpdate(float);
    void CreateExplosionEffect(const CMatrix &, bool);
    virtual void CommitUpdate();
    virtual int Constrain(float);
    virtual void BeginUpdate(float);
    virtual void OnCollision(const CCollision &);
    virtual void Penetrate(const CCollision &);
    CThrownBullet();
    virtual ~CThrownBullet();
    CThrownBullet *nextBullet;                      // +0xc0; the factory helper's list. Descriptive.
    int type;                                       // +0xc4
    ThrownBulletProperties_struct *properties;     // Stored by Init.
    void Init(EThrownBulletTypes, ThrownBulletProperties_struct *, const CVector3 &, const CVector3 &, float, EClsnId, float, ISceneNode *, bool);
    WeakPtr<ISceneNode, 12> owner;                 // +0xcc; GetFiredBy returns its subject at +0xe0.
    BSGO_Dummy scriptNode;                          // +0xe4
    CLightVolumeManager lightVolumes;               // +0x120
    unsigned char unknown_13c[0x140 - 0x13c];
    CVector3 velocity;                              // +0x140
    CVector3 spin;                                  // +0x150; cleared with the velocity by Halt.
    CVector3 field_160;                             // +0x160; Penetrate's surface normal.
    CVector3 field_170, field_180, field_190;       // +0x170: field_190 times the distance moved, plus field_180.
    CVolFiber localVolume;                          // +0x1a0
    CVolFiber worldVolume;                          // +0x1f0
    WeakPtr<CLight, 8> light;                       // +0x240; the pointer is at +0x254.
    IParticleSystem *trail;                         // +0x258
    bool bit31 : 1;
    bool bit30 : 1;
    bool bit29 : 1;       // Bit 29; AttemptUpdate applies gravity while set.
    bool explodeNow : 1;  // Bit 28; Explode sets it to the inverse of bit 27.
    bool caught : 1;      // Bit 27; set by SomebodyCaughtYou.
    bool bit26 : 1;
    bool beingHandled : 1; // Bit 25, cleared when the response ends.
    bool noCatch : 1;     // Bit 24; SomebodyCaughtYou does nothing while set.
    unsigned int unknown_low : 24;
    int impactCount; // +0x260; PlayBackgroundImpactSound increments this before checking its limit.
    // Four observed slots at +0x264..+0x270, initialized by CThrownBullet::Init.
    // This remains a scoped view, not a complete object allocation.
    unsigned long explosionParticleSystems[4];

    virtual EClsnId GetCollisionId() const;
    virtual void SetDamage(float);
    virtual void SetBlastRadius(float);
    virtual void SetExplosionParticleSystem(unsigned long, EXPLOSION_PARTICLE_TYPE);
    void SetDetonationTime(float);
    void Explode();
    virtual void HandleBulletCollision(CBullet *, const CCollision &);
    void Halt();
    void ApplyForceTo(const CVector3 &, float);
    virtual void EnterLightVolume(BPDLightVolume *);
    virtual void ExitLightVolume(BPDLightVolume *);
    virtual BPDLightVolume *GetLightVolume();
    virtual int IsVisible(CDrawContext &) const;
    virtual void Destroy();
    virtual void Shutdown();

#ifdef GAME_WHOLE_FILE
    virtual IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const { return (IVolume *)&localVolume; }
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const { return (IVolume *)&worldVolume; }
    virtual unsigned int IsCollisionEnabled() const { return 1; }
    virtual CLight *GetAttachedLight() const { return (CLight *)light.GetSubject(); } // CLight is incomplete here.
    virtual void SetLightVolumeTransitionDuration(float duration) { lightVolumes.transitionDuration = duration; }
    virtual float GetDamage() const { return properties->damage; }
    virtual ISceneNode *GetFiredBy() const { return owner.Get(); }
    virtual CThrownBullet *AsThrown() { return this; }
    virtual void GetVelocity(CVector3 &value) { value = velocity; }
#else
    virtual IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    virtual unsigned int IsCollisionEnabled() const;
    virtual CLight *GetAttachedLight() const;
    virtual void SetLightVolumeTransitionDuration(float);
    virtual float GetDamage() const;
    virtual ISceneNode *GetFiredBy() const;
    virtual CThrownBullet *AsThrown();
    virtual void GetVelocity(CVector3 &);
#endif
};

typedef char BulletSizeCheck[sizeof(CBullet) == 0xc0 ? 1 : -1];
#endif
