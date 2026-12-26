// AI-assisted scoped reconstruction; see docs/SceneNode.md. The scene container. Included by SceneNode.h: a header of
// its own so that the code its inlines generate stays apart from ISceneNode's.
#ifndef GAME_SCENE_H
#define GAME_SCENE_H
#pragma interface
#include "SceneNode.h"

namespace dwi {
template <class T> class IVisitor {
  public:
    virtual ~IVisitor() {}
    virtual bool Visit(T &) = 0;
};
}
#ifndef SCENE_VISITOR_INSTANTIATION
extern template class dwi::IVisitor<ISceneNode>;
#endif
class IVolume;
class CShadow;
// Member-only prefix of the scene container; visitor routines establish the list
// heads below. This does not establish the complete CScene allocation.
class CScene {
  public:
    CScene();
    ISceneNode *firstNode; // +0x00
    ISceneNode *lastNode;  // +0x04
    CPlayerObject *players[4]; // +0x08
    CWorldObject *world; // +0x18
    CCamera *camera;     // +0x1c
    CSkyBox *skyBox;     // +0x20
    CStaticObject *firstStaticObject; // +0x24
    CStaticObject *lastStaticObject;  // +0x28
    CAnimObject *firstAnimObject;   // +0x2c
    CAnimObject *lastAnimObject;    // +0x30
    CLight *firstLight;        // +0x34
    CLight *lastLight;         // +0x38
    CProjector *firstProjector;    // +0x3c
    CProjector *lastProjector;     // +0x40
    int nodeCount;                 // +0x44
    int staticObjectCount;         // +0x48
    int animObjectCount;           // +0x4c
    int lightCount;                // +0x50
    int projectorCount;            // +0x54
    int locked; // +0x58: changes queue while set; see Lock and Unlock.
    int playerCount; // +0x5c
    // +0x60, +0x78, +0x90: what the last Draw found; the shadows add themselves while they draw.
    dwi::fast_vec<CLight *> visibleLights;
    dwi::fast_vec<CShadow *> visibleShadows;
    dwi::fast_vec<CProjector *> visibleProjectors;
    // +0xa8, +0xd4: the two sweep lists.
    dwi::list<ISceneNode::SExtent> extents0, extents1;
    // A node pair met by a sweep, kept in address order. Only the fields used here are known.
    union UNodePair {
        struct {
            ISceneNode *first;
            ISceneNode *second;
            signed char order;
        } nodes;
        unsigned char data[16];
    };
    // +0x100, +0x118: the pairs found by the two sweeps.
    dwi::fast_vec<UNodePair> pairs0, pairs1;
    // +0x130: the live collisions. The iterator clears its pointer on destruction; the inline
    // operations that need the complete CCollision are in SceneCollisions.h.
    struct SCollisionIter {
        SCollisionIter(CCollision *q) : p(q) {}
        SCollisionIter(const SCollisionIter &o) : p(o.p) {}
        ~SCollisionIter() { p = 0; }
        bool operator!=(const SCollisionIter &o) const { return p != o.p; }
        SCollisionIter &operator++();
        CCollision *p;
    };
    struct SCollisionConstIter {
        SCollisionConstIter(const SCollisionIter &o) : p(o.p) {}
        SCollisionConstIter(const SCollisionConstIter &o) : p(o.p) {}
        ~SCollisionConstIter() { p = 0; }
        bool operator!=(const SCollisionIter &o) const { return p != o.p; }
        SCollisionConstIter &operator++();
        const CCollision *p;
    };
    struct SCollisionVec {
        SCollisionVec() : count(0), capacity(0), data(0), owned(1) {}
        SCollisionIter Begin() { return SCollisionIter(data); }
        SCollisionIter End();
        void Clear();
        void PushBack(const CCollision &);
        int Size() const { return count; }
        int count;
        int capacity;
        CCollision *data;
        int owned;
    } collisions;
    // An excluded node pair, kept in address order, and a value.
    struct SExclusionEntry {
        SExclusionEntry(const ISceneNode *, const ISceneNode *, float);
        const ISceneNode *low;
        const ISceneNode *high;
        float value;
        SExclusionEntry &operator=(const SExclusionEntry &other) {
            low = other.low;
            high = other.high;
            value = other.value;
            return *this;
        }
        bool operator==(const SExclusionEntry &other) const { return low == other.low && high == other.high; }
    };
    // +0x140. SweepExtents takes this vector and the constructor sets its capacity.
    struct SExclusionList : dwi::fast_vec<SExclusionEntry> {
        SExclusionList(int grow) : dwi::fast_vec<SExclusionEntry>(grow) {}
        SExclusionEntry *Begin() { return data; }
        SExclusionEntry *End() { return data + count; }
        void Clear() { count = 0; }
        void Erase(SExclusionEntry *entry) {
            SExclusionEntry *end = End();
            SExclusionEntry *to = entry;
            for (SExclusionEntry *from = entry + 1; from != end;)
                *to++ = *from++;
            count--;
        }
    } exclusions;
    // A deferred scene change: the handler to run and its two arguments.
    struct SModCommand {
        void (CScene::*function)(SModCommand &);
        void *arg0;
        void *arg1;
    };
    // +0x158. The constructor initializes the same six words as the other fast vectors.
    struct SCommandQueue : dwi::fast_vec<SModCommand> {
        SCommandQueue(int grow) : dwi::fast_vec<SModCommand>(grow) {}
        SModCommand *End() { return data + count; }
        void Clear() { count = 0; }
    } queue;
    void AddPlayer(CPlayerObject *);
    void SetWorld(CWorldObject *);
    void SetCamera(CCamera *);
    void SetSkyBox(CSkyBox *);
    void AddPlayer_now(SModCommand &);
    void SetWorld_now(SModCommand &);
    void SetCamera_now(SModCommand &);
    void SetSkyBox_now(SModCommand &);
    void AddNode_now(SModCommand &);
    void RemoveNode_now(SModCommand &);
    void AddNodeExtents(ISceneNode &);
    void RemoveNodeExtents(ISceneNode &);
    void Update(float);
    void Draw(CDrawContext &, CFog &);
    void SweepAllExtents();
    int DetectSlowCollisions(float);
    int DetectFastCollisions(float);
    // Node list iterator returned by value.
    class NodeIterator {
      public:
        NodeIterator(ISceneNode *n) : node(n) {}
        NodeIterator(const NodeIterator &other) : node(other.node) {}
        ISceneNode *node;
    };
    NodeIterator GetNodesBegin() const;
    NodeIterator GetNodesEnd() const;
    void Lock();
    void Unlock();
    void Reset();
    void Shutdown();
    void Add(ISceneNode &, ISceneNode *);
    void Remove(ISceneNode &);
    int IsNodeInScene(const ISceneNode *) const;
    CPlayerObject *GetPlayer(int) const;
    CPlayerObject *FindClosestPlayer(const CVector3 &);
    void ExcludeCollision(const ISceneNode &, const ISceneNode &, int);
    void ReOrder(ISceneNode *, ISceneNode *);
    void IncludeCollision(const ISceneNode &, const ISceneNode &);
    bool VisitAllStaticObjects(dwi::IVisitor<ISceneNode> &);
    bool VisitAllLights(dwi::IVisitor<ISceneNode> &);
    bool VisitAllNodesInVolume(dwi::IVisitor<ISceneNode> &, const IVolume &, ISceneNode::EVolumeType, bool);
};
extern CScene g_scene;
#endif
