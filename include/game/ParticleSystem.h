// AI-assisted reconstruction from GR8E69; see docs/ParticleRecipes.md. The names of data members and helper types are
// descriptive.
#ifndef GAME_PARTICLE_SYSTEM_H
#define GAME_PARTICLE_SYSTEM_H
#pragma interface
#include "CMatrix.h"
#include "CVector3.h"
#include "IParticleSystem.h"
#include "FreePool.h"

// Bit positions are established by the matching accessors; names are descriptive.
// This view relies on the target compiler's big-endian bitfield layout.
struct ParticleFlags {
    unsigned int unknown_31 : 1;
    unsigned int active : 1;
    unsigned int unknown_29 : 1;
    unsigned int moving : 1;
    unsigned int rotating : 1;
    unsigned int destroyable : 1;
    unsigned int dying : 1;
    unsigned int fade : 1;
    unsigned int eternal : 1;
    unsigned int profile : 1;
    unsigned int unknown_low22 : 22;
};
class CColor;
struct ParticleVertex {
    CVector3 position;
    float u, v;
} __attribute__((aligned(16)));
typedef char ParticleVertexStride[sizeof(ParticleVertex) == 32 ? 1 : -1];
class CScreen;
class CScene;
// Offsets +56 through +143 are scoped storage views.
// UseFade is the only virtual slot (108) this class adds.
class CParticleSystem : public IParticleSystem {
  public:
    unsigned char unknown_38[0x40 - 0x38];
    // Five vectors the constructor default-constructs; the names are placeholders.
    CVector3 vector40, vector50, vector60, vector70, vector80;
    CheckedMatrix localToWorld;
    CVector3 initialVelocity;
    CVector3 acceleration;
    CVector3 particleAcceleration;
    CheckedMatrix matrix100;   // +0x100; Attach sets this to the supplied offset or slot zero.
    CProcParticleDef *definition;
    CMatrix *attachMatrix;      // +0x144
    float distanceSquared; // +0x148, camera to system center, written by Render.
    float startTicks;           // +0x14c; this and the three below are all set from the clock by Init. Inferred.
    float deactivationTicks;
    float unknown_154, unknown_158, unknown_15c;
    unsigned int seed;
    float fadeInScale, fadeOutScale, fadeOutOffset; // +0x164: inferred from SetupAlphaFade.
    ParticleFlags flags;
    unsigned char unknown_174[12];
    static ParticleVertex m_PVerts[4]; // The corners of the quad that Render is writing.
    virtual ~CParticleSystem();
    virtual void MarkForDestruction(int);
    virtual void Destroy();
    CParticleSystem();
    void Init(CParticleDef *);
    void Reload();
    void BeginUpdate(float);
    void UpdateBoundingBox();
    static void ResetSystem();
    static void InitClass(CScreen *, CScene *);
    static CParticleSystem *Create(CParticleDef *);
    int IsVisible(CDrawContext &) const;
    void Draw(CDrawContext &);
    static CParticleSystem *AllocSystem(int);
    int Detach();
    int Attach(ISceneNode &, CMatrix *, unsigned int);
    static void ReleaseSystem(CParticleSystem *);
    void *operator new(unsigned int, void *);
    void operator delete(void *);
    void DeActivate();
    void Terminate();
    void Stop() { DeActivate(); }
    void Start() { flags.active = 1; }
    unsigned int IsEternal() const { return flags.eternal; }
    unsigned int IsActive() const { return flags.active; }
    unsigned int IsDying() const { return flags.dying; }
    unsigned int IsMoving() const { return flags.moving; }
    unsigned int IsRotating() const { return flags.rotating; }
    unsigned int IsDestroyable() const { return flags.destroyable; }
    virtual unsigned int UseFade() const { return flags.fade; }
    void SetDestroyable(bool enabled) { flags.destroyable = enabled; }
    CProcParticleDef *GetDef() const { return definition; }
    void Profile(bool enabled) { flags.profile = enabled; }
    void GetLocalToWorld(CMatrix &) const;
    void SetLocalToWorld(const CMatrix &);
    void GetTMLocalToWorld(CMatrix &) const;
    void SetTMLocalToWorld(const CMatrix &);
    void PreTransform(const CMatrix &);
    void Transform(const CMatrix &);
    void Move(const CVector3 &);
    void Rotate(const CVector3 &, float);
    void Pitch(float);
    void Roll(float);
    void Yaw(float);
    void SetPosition(const CVector3 &);
    void SetBasis(const CVector3 &, const CVector3 &, const CVector3 &);
    void Orthonormalize();
    void GetParticleAlpha(float &, float &, float &) const;
    void GetParticleColor(CColor &, CColor &, CColor &, CColor &) const;
    unsigned int GetSeed() const;
    void SetSeed(unsigned int);
    int GetRenderType() const;
    int GetEmmisionRate() const;
    int GetEmmisionDelay() const;
    float GetSystemLifetime() const;
    float GetParticleLifetime() const;
    void GetParticleRotation(float &, float &) const;
    void GetParticleFade(float &, float &) const;
    void SetupAlphaFade();
    void Render(CDrawContext &);
    static void ExecuteDraw(CDrawContext &, void **);
    void HandleEvent(ISubject *, ESubjectEvent);
    void GetParticlePosition(CVector3 &, CVector3 &) const;
    void GetParticleVelocity(CVector3 &, CVector3 &) const;
    void GetSystemInitialVelocity(CVector3 &) const;
    void GetSystemAcceleration(CVector3 &) const;
    void GetParticleAcceleration(CVector3 &) const;
    void SetSystemInitialVelocity(const CVector3 &);
    void SetSystemAcceleration(const CVector3 &); // This and RemovedFunction are stand-ins; see particlesystem.cpp.
    CVector3 RemovedFunction() const;
    void GetPosition(CVector3 &) const;
    void GetRightward(CVector3 &) const;
    void GetForward(CVector3 &) const;
    void GetUpward(CVector3 &) const;
    void GetParticleSize(CVector3 &, CVector3 &, float &) const;
    int GetFogEnable() const;
    void SetParticleLifetime(float);
    unsigned int IsDrawEnabled() const;
    IMovingSceneNode *AsMovingNode();
    const IMovingSceneNode *AsMovingNode() const;
    CParticleSystem *AsProceduralParticleSystem() { return this; }
    const CParticleSystem *AsProceduralParticleSystem() const { return this; }
    void Reset();
    void Halt();
};
typedef FreePool<CParticleSystem> ParticleSystemList;
typedef ParticleSystemList::Node ParticlePoolNode;
extern ParticleSystemList g_particleSystemList;
typedef char ParticleSystemSizeCheck[sizeof(CParticleSystem) == 384 ? 1 : -1];
typedef char ParticleNodeSizeCheck[sizeof(ParticlePoolNode) == 400 ? 1 : -1];
#endif
