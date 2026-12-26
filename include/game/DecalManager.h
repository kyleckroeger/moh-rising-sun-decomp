#ifndef GAME_DECAL_MANAGER_H
#define GAME_DECAL_MANAGER_H
// AI-assisted reconstruction of CDecalManager; see docs/Rendering.md. Method names come from the symbol
// table. Member names are inferred from use and only the touched offsets are established.
#include "SceneNode.h"
#include "DecalStorage.h"
class CCollision;
class CDrawContext;
struct SClsnContact;
class CDecalManager : public ISceneNode {
  public:
    _STL::allocator<Decal> allocator;
    int decalCount; // +60: live decals across all sets. AcquireDecal recycles at 256.
    _STL::vector<DecalSet> sets;
    EAGL::DrawTextured renderer;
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
typedef char DecalManagerSizeCheck[sizeof(CDecalManager) == 300 ? 1 : -1];
#endif
