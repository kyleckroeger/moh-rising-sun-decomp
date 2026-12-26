// AI-assisted reconstruction from GR8E69; see docs/ParticleRecipes.md. The names of data members and helper types are
// descriptive.
#ifndef GAME_MESH_PARTICLE_SYSTEM_H
#define GAME_MESH_PARTICLE_SYSTEM_H
#pragma interface
#include "CMatrix.h"
#include "CVector3.h"
#include "IParticleSystem.h"
#include "FreePool.h"
#include "MeshParticle.h"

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
class MeshParticleSystem : public IParticleSystem {
  public:
    unsigned char unknown_38[0x40 - 0x38];
    CMatrix localToWorld;       // +64
    CMatrix attachOffset;       // +128: applied after the attach matrix. Name inferred.
    CVector3 center;            // +192
    MeshParticleList particles; // +208
    CMeshParticleDef *definition; // +216
    CMatrix *attachMatrix;      // +220
    float radius;               // +224
    float unknown_e4, unknown_e8; // +228, +232: set by Init; names placeholders.
    float deactivationTicks;    // +236
    MeshParticleFlags flags;    // +240
    unsigned char unknown_f4[12];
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
    void Stop() { flags.active = 0; }
    void Start() {
        if (!flags.dying)
            flags.active = 1;
    }
    unsigned int IsEternal() const { return flags.eternal; }
    unsigned int IsActive() const { return flags.active; }
    unsigned int IsDying() const { return flags.dying; }
    unsigned int IsMoving() const { return 0; }
    unsigned int IsRotating() const { return 0; }
    unsigned int IsDestroyable() const { return flags.destroyable; }
    void SetDestroyable(bool destroyable) { flags.destroyable = destroyable; }
    CMeshParticleDef *GetDef() const { return definition; }
    MeshParticleSystem *AsMeshParticleSystem() { return this; }
    const MeshParticleSystem *AsMeshParticleSystem() const { return this; }
    void MarkForDestruction(int);
};
typedef FreePool<MeshParticleSystem> MeshParticleSystemList;
typedef MeshParticleSystemList::Node MeshParticlePoolNode;
extern MeshParticleSystemList g_meshParticleSystemList;
typedef char MeshSystemSizeCheck[sizeof(MeshParticleSystem) == 256 ? 1 : -1];
typedef char MeshNodeSizeCheck[sizeof(MeshParticlePoolNode) == 272 ? 1 : -1];
#endif
