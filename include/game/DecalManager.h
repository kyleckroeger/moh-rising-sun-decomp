#ifndef GAME_DECAL_MANAGER_H
#define GAME_DECAL_MANAGER_H
#pragma interface
// AI-assisted scoped view of CDecalManager; see docs/Rendering.md. Method names come from the symbol
// table. Member names are inferred from use and only the touched offsets are established.
#include "SceneNode.h"
#include "SceneNodeFields.h"
class CCollision;
class CDrawContext;
struct SClsnContact;
class Decal;
class CDecalManager : public ISceneNode {
  public:
    SceneNodeField word18, word1c, word20, word24, word28, word2c, word30, word34; // Cleared at construction.
#ifdef DECAL_MANAGER_STORAGE
    _STL::allocator<Decal> allocator;
#else
    unsigned int unknown_38;
#endif
    int decalCount; // +60: live decals across all sets. AcquireDecal recycles at 256.
#ifdef DECAL_MANAGER_STORAGE
    _STL::vector<DecalSet> sets;
    EAGL::DrawTextured renderer;
#else
    // Opaque to other units to avoid introducing STL and EAGL dependencies.
    unsigned char sets[16];
    unsigned char renderer[220];
#endif
    CDecalManager();
    virtual ~CDecalManager();
    void Init();
    virtual void BeginUpdate(float);
    static CDecalManager *GetSingleton();
    static void ResetSingleton();
    static void ClearDecals();
    static void Reset();
    static void AddBulletDecal(const CCollision &, bool);
    Decal *AcquireDecal(int);
    void InitDecalFromCollision(Decal &, const SClsnContact *, bool);
    int IsVisible(CDrawContext &) const;
    unsigned int IsDrawEnabled() const;
    void Draw(CDrawContext &);
    static void ExecuteDraw(CDrawContext &, void **);
};
#endif
