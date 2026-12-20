// AI-assisted reconstruction of GR8E69. See docs/research/scene-constraints.md.
#include "SceneCollisions.h"

template <class T> static inline T *AllocateArray(int count) {
    return (T *)DWI_allocalign("source/tl/dwi_memory.h:56", count * sizeof(T), 16, 1024);
}

template <class T> static inline void Allocate(dwi::fast_vec<T> &v, int capacity) {
    if (v.owned && v.data)
        DWI_free(v.data);
    v.data = AllocateArray<T>(capacity);
    v.capacity = capacity;
    v.owned = 1;
}

typedef CScene::SCollisionIter CollisionIter;
static inline CollisionIter Copy(CollisionIter it, CollisionIter end, CollisionIter out) {
    while (it != end) {
        *out.p = *it.p;
        ++out;
        ++it;
    }
    return out;
}

static inline void Reserve(CScene::SCollisionVec &v, int capacity) {
    if (capacity > v.capacity) {
        CCollision *storage = AllocateArray<CCollision>(capacity);
        Copy(v.Begin(), v.End(), CollisionIter(storage));
        v.Clear();
        if (v.owned)
            DWI_free(v.data);
        v.data = storage;
        v.capacity = capacity;
        v.owned = 1;
    }
}

CScene::CScene()
    : firstNode(0), world(0), camera(0), firstStaticObject(0), lastStaticObject(0),
      firstAnimObject(0), lastAnimObject(0), firstLight(0), lastLight(0), firstProjector(0),
      lastProjector(0), nodeCount(0), staticObjectCount(0), animObjectCount(0), lightCount(0),
      projectorCount(0), locked(0), playerCount(0), fast60(2), fast78(0xdeadbeef),
      fast90(0xdeadbeef), pairs0(5), pairs1(6), exclusions(9), queue(10) {
    for (int i = 3; i >= 0; --i)
        players[i] = 0;
    Allocate(fast60, 20);
    Allocate(fast78, 20);
    Allocate(fast90, 20);
    extents0.reserve(1024);
    extents1.reserve(1024);
    Allocate(pairs0, 2048);
    Allocate(pairs1, 2048);
    Reserve(collisions, 2048);
    Allocate(exclusions, 2048);
    Allocate(queue, 256);
}
