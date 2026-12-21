#ifndef GAME_PARTICLE_RECIPE_H
#define GAME_PARTICLE_RECIPE_H
#pragma interface
#include "CMatrix.h"
#include "CVector3.h"
#include "SceneNode.h"

// Scoped GameCube storage views established by the recipe getters/setters.
// Names of data members and helper types are descriptive. These are prefixes,
// not complete class declarations or allocation sizes; see docs/ParticleRecipes.md.
// A recipe-entry prefix: the value at +8 is accessed as an int or float.
#include "ParticleDef.h"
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
// Only a packed four-byte color prefix is accessed; full CColor remains opaque.
class CColor;
class CParticleSystem;
class MeshParticleSystem;
// Virtual slots 89-107, in the order of the original IParticleSystem table at
// 0x802e2048. Return types repeat the accepted overrides' scoped choices or are
// void placeholders. The zeroed prefix is relative to the scoped scene node.
class IParticleSystem : public IMovingSceneNode {
  public:
    IParticleSystem();
    virtual ~IParticleSystem();
    unsigned int unknown_18[8]; // Cleared on construction. The declaring base is unknown.
    virtual void Init(CParticleDef *);
    virtual void Reload();
    virtual void DeActivate();
    virtual void Terminate();
    virtual void Stop();
    virtual void Start();
    virtual unsigned int IsEternal() const;
    virtual unsigned int IsActive() const;
    virtual unsigned int IsDying() const;
    virtual unsigned int IsMoving() const;
    virtual unsigned int IsRotating() const;
    virtual unsigned int IsDestroyable() const;
    virtual void SetDestroyable(bool);
    virtual CParticleDef *GetDef() const;
    virtual void Profile(bool);
    virtual CParticleSystem *AsProceduralParticleSystem();
    virtual const CParticleSystem *AsProceduralParticleSystem() const;
    virtual MeshParticleSystem *AsMeshParticleSystem();
    virtual const MeshParticleSystem *AsMeshParticleSystem() const;
};
// A member matrix whose default construction runs the class-initialization check, in member order.
struct CheckedMatrix : public CMatrix {
    CheckedMatrix() {
        if (!s_ClassInit)
            InitClass();
    }
    CMatrix &operator=(const CMatrix &other) { return CMatrix::operator=(other); }
};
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
    void Start();
    void DeActivate();
    void Terminate();
    void Stop();
    unsigned int IsEternal() const;
    unsigned int IsActive() const;
    unsigned int IsDying() const;
    unsigned int IsMoving() const;
    unsigned int IsRotating() const;
    unsigned int IsDestroyable() const;
    virtual unsigned int UseFade() const;
    void SetDestroyable(bool);
    CProcParticleDef *GetDef() const;
    void Profile(bool);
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
    CParticleSystem *AsProceduralParticleSystem();
    const CParticleSystem *AsProceduralParticleSystem() const;
    void Reset();
    void Halt();
};
// Scoped view: offsets are those the reconstructed methods touch. Bases are inferred from the table.
struct MeshParticleFlags {
    unsigned int destroyable : 1;
    unsigned int eternal : 1;
    unsigned int active : 1;
    unsigned int dying : 1;
    unsigned int running : 1; // Inferred: Terminate clears it.
    unsigned int unknown_low27 : 27;
};
class CMeshParticleDef;
class MeshParticle;
namespace _STL {
template <class T> class allocator;
template <class T> struct _Nonconst_traits;
template <class T, class Traits> struct _List_iterator;
template <class T, class A> class list;
}
typedef _STL::list<MeshParticle, _STL::allocator<MeshParticle> > MeshParticleList;
typedef _STL::_List_iterator<MeshParticle, _STL::_Nonconst_traits<MeshParticle> > MeshParticleIterator;
class MeshParticleSystem : public IParticleSystem {
  public:
    unsigned char unknown_38[0x40 - 0x38];
    CMatrix localToWorld;       // +64
    CMatrix attachOffset;       // +128: applied after the attach matrix. Name inferred.
    float center[3];            // +192
    float centerW;              // +204, initialized to one.
    unsigned char particles[8]; // +208: an _STL::list<MeshParticle>, held as storage so this header needs no STL.
    CMeshParticleDef *definition; // +216
    CMatrix *attachMatrix;      // +220
    float radius;               // +224
    float unknown_e4, unknown_e8; // +228, +232: set by Init; names placeholders.
    float deactivationTicks;    // +236
    MeshParticleFlags flags;    // +240
    unsigned char unknown_f4[12];
    MeshParticleList &Particles() { return *(MeshParticleList *)particles; }
    static void Init();
    static void DeInit();
    void Init(CParticleDef *);
    int Attach(ISceneNode &, CMatrix *, unsigned int);
    int Detach();
    void Draw(CDrawContext &);
    static void DrawParticles(CDrawContext &, void **);
    static MeshParticleSystem *AllocSystem(int);
    static void ReleaseSystem(MeshParticleSystem *);
    void Destroy();
    void HandleEvent(ISubject *, ESubjectEvent);
    static MeshParticleSystem *Create(CParticleDef *);
    MeshParticleSystem();
    virtual ~MeshParticleSystem();
    void *operator new(unsigned int, void *);
    void operator delete(void *);
    int IsVisible(CDrawContext &) const;
    unsigned int IsDrawEnabled() const;
    void SetTMLocalToWorld(const CMatrix &);
    void Reload();
    void DeActivate();
    void Terminate();
    void ReleaseParticles();
    void BeginUpdate(float);
    void AddParticles(float);
    void UpdateParticles(float);
    static MeshParticle *AllocParticle(MeshParticleList &);
    static void ReleaseParticle(MeshParticleList &, MeshParticleIterator &);
    void Stop();
    void Start();
    unsigned int IsEternal() const;
    unsigned int IsActive() const;
    unsigned int IsDying() const;
    unsigned int IsMoving() const;
    unsigned int IsRotating() const;
    unsigned int IsDestroyable() const;
    void SetDestroyable(bool);
    CMeshParticleDef *GetDef() const;
    MeshParticleSystem *AsMeshParticleSystem();
    const MeshParticleSystem *AsMeshParticleSystem() const;
    void MarkForDestruction(int);
};
// The original 20-byte global particle-system pool: a storage block threaded
// through the link at +0x180 into used and free lists. Member names are descriptive.
struct ParticlePoolNode {
    unsigned char object[sizeof(CParticleSystem)];
    ParticlePoolNode *next;
    unsigned char unknown_184[12];
};
typedef char ParticleSystemSizeCheck[sizeof(CParticleSystem) == 384 ? 1 : -1];
typedef char ParticleNodeSizeCheck[sizeof(ParticlePoolNode) == 400 ? 1 : -1];
struct ParticleSystemList {
    ParticlePoolNode *storage;
    ParticlePoolNode *active;
    ParticlePoolNode *free;
    int capacity;
    int count;
};
extern ParticleSystemList g_particleSystemList;
// Placement new takes 256 bytes. The pool owns the link and the rest of its 272-byte stride.
struct MeshParticlePoolNode {
    unsigned char object[sizeof(MeshParticleSystem)];
    MeshParticlePoolNode *next;
    unsigned char unknown_104[12];
};
typedef char MeshSystemSizeCheck[sizeof(MeshParticleSystem) == 256 ? 1 : -1];
typedef char MeshNodeSizeCheck[sizeof(MeshParticlePoolNode) == 272 ? 1 : -1];
struct MeshParticleSystemList {
    MeshParticlePoolNode *storage;
    MeshParticlePoolNode *active;
    MeshParticlePoolNode *free;
    int capacity;
    int count;
};
extern MeshParticleSystemList g_meshParticleSystemList;
// Free function; the shared seed it advances is original external storage.
unsigned int IncrementSeed(unsigned int, int);
// Write only the independently established three-float CVector3 prefix.
inline void SetVectorPrefix(CVector3 &result, float x, float y, float z) {
    float *p = reinterpret_cast<float *>(&result);
    p[0] = x;
    p[1] = y;
    p[2] = z;
}
#endif
