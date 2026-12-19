// AI-assisted reconstruction of part of scene.cpp from GR8E69. See docs/SceneNode.md.
// The CC0 Frontline scene update and sweep draft helped identify the control flow.
#include "SceneCollisions.h"
#include "DrawContext.h"
#include "CVector3.h"
#include <math.h>

struct SceneNodeLink {
    unsigned char unknown00[28];
    ISceneNode *next;
};
inline bool operator!=(const CScene::NodeIterator &a, const CScene::NodeIterator &b) { return a.node != b.node; }
inline void Next(CScene::NodeIterator &it) { it.node = ((SceneNodeLink *)it.node)->next; }

static inline const float &MinStep(const float &a, const float &b) {
    if (!(a <= b))
        return b;
    return a;
}

static const float zero[1] __attribute__((section(".rodata.zero"))) = {0.0f};

void CScene::Update(float dt) {
    static bool isCSFWarningEnabled = true;
    if (dt == zero[0])
        return;
    if (!(dt <= 6.0f))
        dt = 6.0f;
    // A timer that expires here stays in the list until the next update.
    SExclusionEntry *entry = exclusions.Begin();
    while (entry != exclusions.End()) {
        if (entry->value == zero[0]) {
            exclusions.Erase(entry);
        } else {
            if (!(entry->value <= zero[0])) {
                entry->value -= (int)dt;
                if (!(entry->value >= zero[0]))
                    entry->value = zero[0];
            }
            ++entry;
        }
    }

    {
        Lock();
        {
            for (NodeIterator it = GetNodesBegin(); it != GetNodesEnd(); Next(it))
                it.node->BeginUpdate(dt);
        }
        if (skyBox)
            ((ISceneNode *)skyBox)->BeginUpdate(dt);
        {
            for (NodeIterator it = GetNodesBegin(); it != GetNodesEnd(); Next(it))
                it.node->UpdateAI(dt);
        }
        {
            for (NodeIterator it = GetNodesBegin(); it != GetNodesEnd(); Next(it))
                it.node->CommitAI();
        }
        Unlock();
    }

    int count = (int)(dt * 64.0f) + 1;
    float step = MinStep(dt, 1.0f);
    float current = zero[0];
    float end = step;
    float prev = dt;
    // Non-bullets use bounded slices. Bullets get the full clamped interval below.
    float slice;
    for (int i = 1; i <= count; ++i) {
        slice = end - current;
        if (!(slice <= step)) {
            slice = step;
            end = current + slice;
        }
        if (slice < 1.0f / 64.0f)
            goto tooSmall;
        Lock();
        for (NodeIterator it = GetNodesBegin(); it != GetNodesEnd(); Next(it)) {
            if (!it.node->AsBullet())
                it.node->AttemptUpdate(slice);
        }
        if (DetectSlowCollisions(slice) && collisions.Size()) {
            for (SCollisionConstIter c = collisions.Begin(); c != collisions.End(); ++c) {
                ((ISceneNode *)c.p->first)->OnCollision(*c.p);
                ((ISceneNode *)c.p->second)->OnCollision(*c.p);
            }
        }
        for (NodeIterator it = GetNodesBegin(); it != GetNodesEnd(); Next(it)) {
            if (!it.node->AsBullet()) {
                it.node->Constrain(1.0f);
                it.node->CommitUpdate();
            }
        }
        if (dt - end < 1.0f / 64.0f) {
            Unlock();
            break;
        }
        current = end;
        end = prev;
        prev = dt;
        Unlock();
    }

    {
        Lock();
        for (NodeIterator it = GetNodesBegin(); it != GetNodesEnd(); Next(it)) {
            if (!it.node->AsBullet())
                it.node->PostUpdate(dt);
        }
        Unlock();
    }

    {
        isCSFWarningEnabled = true;
        slice = dt;
        Lock();
        for (NodeIterator it = GetNodesBegin(); it != GetNodesEnd(); Next(it)) {
            if (it.node->AsBullet())
                it.node->AttemptUpdate(slice);
        }
        if (DetectFastCollisions(slice)) {
            for (SCollisionConstIter c = collisions.Begin(); c != collisions.End(); ++c) {
                ISceneNode *a = (ISceneNode *)c.p->first;
                ISceneNode *b = (ISceneNode *)c.p->second;
                ISceneNode *bullet = (ISceneNode *)a->AsBullet();
                if (!bullet)
                    bullet = (ISceneNode *)b->AsBullet();
                else if (b->AsBullet())
                    continue;
                // Fast detection supplies a bullet in at least one slot.
                bullet->AttemptUpdate(c.p->unknown_08);
                bullet->OnCollision(*c.p);
            }
        }
        for (NodeIterator it = GetNodesBegin(); it != GetNodesEnd(); Next(it)) {
            if (it.node->AsBullet()) {
                it.node->Constrain(1.0f);
                it.node->CommitUpdate();
            }
        }
        Unlock();
    }

    return;

tooSmall:
    if (isCSFWarningEnabled)
        isCSFWarningEnabled = false;
    Lock();
    for (NodeIterator it = GetNodesBegin(); it != GetNodesEnd(); Next(it)) {
        IMovingSceneNode *moving = it.node->AsMovingNode();
        if (moving)
            moving->Halt();
        it.node->AttemptUpdate(zero[0]);
        it.node->Constrain(1.0f);
        it.node->CommitUpdate();
    }
    Unlock();
}

// Lock defers scene changes. Unlock runs the queued changes in order.

void CScene::Lock() {
    locked = 1;
}

void CScene::Unlock() {
    locked = 0;
    SModCommand *command = queue.items;
    while (command != queue.End()) {
        SModCommand current = *command++;
        (this->*current.function)(current);
    }
    queue.count = 0;
}

class CWorldObject {
  public:
    void DrawShadows(CDrawContext &);
};
struct SceneDrawListLink {
    unsigned char unknown00[60];
    ISceneNode *next;
};
struct SceneDrawProjector {
    unsigned char unknown00[592];
    int enabled; // +0x250
};
void CScene::Draw(CDrawContext &context, CFog &sceneFog) {
    context.sceneCamera = camera;
    context.fog = &sceneFog;
    context.visibleLists[0] = &fast60;
    context.visibleLists[1] = &fast78;
    context.visibleLists[2] = &fast90;
    fast60.clear();
    fast78.clear();
    fast90.clear();
    ISceneNode *node;
    for (node = firstLight; node; node = ((SceneDrawListLink *)node)->next) {
        if (node->IsVisible(context))
            fast60.push_back(node);
    }
    for (node = firstProjector; node; node = ((SceneDrawListLink *)node)->next) {
        if (((SceneDrawProjector *)node)->enabled && node->IsVisible(context))
            fast90.push_back(node);
    }
    Lock();
    context.InitCommands();
    if (skyBox)
        ((ISceneNode *)skyBox)->Draw(context);
    for (NodeIterator it = GetNodesBegin(); it != GetNodesEnd(); Next(it)) {
        if (it.node->IsDrawEnabled() && it.node->IsVisible(context))
            it.node->Draw(context);
    }
    world->DrawShadows(context);
    context.ExecCommands();
    Unlock();
}

// CScene::FindClosestPlayer returns the player nearest a point.

CPlayerObject *CScene::FindClosestPlayer(const CVector3 &point) {
    float best = 3.4028235e+38f;
    CPlayerObject *closest = 0;
    CVector3 position;
    for (int i = 0; i < playerCount; i++) {
        ((ISceneNode *)players[i])->GetPosition(position);
        position -= point;
        float distance = sqrtf(position.LengthSquared());
        if (!(distance >= best)) {
            closest = players[i];
            best = distance;
        }
    }
    return closest;
}

static bool CmpExtents(const ISceneNode::SExtent &a, const ISceneNode::SExtent &b) {
    return a.position < b.position || (a.position == b.position && a.isBegin && !b.isBegin);
}

// CScene::AddNodeExtents enters a node's begin and end extents on both sweep lists. RemoveNodeExtents
// takes them off again and clears the node's links to them.
struct SceneNodeExtents {
    unsigned char unknown00[32];
    ISceneNode::SExtent *extents[4];
};
void CScene::AddNodeExtents(ISceneNode &node) {
    SceneNodeExtents &links = (SceneNodeExtents &)node;
    ISceneNode::SExtent extent;
    extent.node = &node;
    extent.isBegin = 1;
    links.extents[0] = &*extents0.insert(extents0.end(), extent);
    extent.isBegin = 0;
    links.extents[1] = &*extents0.insert(extents0.end(), extent);
    extent.isBegin = 1;
    links.extents[2] = &*extents1.insert(extents1.end(), extent);
    extent.isBegin = 0;
    links.extents[3] = &*extents1.insert(extents1.end(), extent);
}
inline bool operator==(const ISceneNode::SExtent &a, const ISceneNode::SExtent &b) {
    return a.node == b.node && a.isBegin == b.isBegin;
}
template <class I, class T> inline I Find(I first, I last, const T &value) {
    I i = first;
    for (; i != last; ++i)
        if (*i == value)
            break;
    return i;
}
void CScene::RemoveNodeExtents(ISceneNode &node) {
    SceneNodeExtents &links = (SceneNodeExtents &)node;
    dwi::list<ISceneNode::SExtent>::iterator it(0);
    ISceneNode::SExtent key;
    key.node = &node;
    key.isBegin = 1;
    it = Find(extents0.begin(), extents0.end(), key);
    if (it != extents0.end())
        extents0.erase(it);
    links.extents[0] = 0;
    key.isBegin = 0;
    it = Find(extents0.begin(), extents0.end(), key);
    if (it != extents0.end())
        extents0.erase(it);
    links.extents[1] = 0;
    key.isBegin = 1;
    it = Find(extents1.begin(), extents1.end(), key);
    if (it != extents1.end())
        extents1.erase(it);
    links.extents[2] = 0;
    key.isBegin = 0;
    it = Find(extents1.begin(), extents1.end(), key);
    if (it != extents1.end())
        extents1.erase(it);
    links.extents[3] = 0;
}

extern unsigned char g_theCollisionTable[1035];

static inline unsigned char GetCollisionOrder(EClsnId a, EClsnId b) {
    if ((int)a == -1 || (int)b == -1)
        return 0;
    int i;
    if (a <= b)
        i = ((b * (b + 1)) >> 1) + a;
    else
        i = ((a * (a + 1)) >> 1) + b;
    return g_theCollisionTable[i];
}

template <class T> static inline T *FindEntry(T *first, T *last, const T &value) {
    for (; first != last; ++first) {
        if (*first == value)
            break;
    }
    return first;
}

static inline void Erase(dwi::fast_vec<ISceneNode *> &active, ISceneNode **out) {
    ISceneNode **end = active.end();
    for (ISceneNode **it = out + 1; it != end; ++it)
        *out++ = *it;
    active.pop_back();
}

static inline void SetPair(CScene::UNodePair &pair, ISceneNode *other, ISceneNode *node, signed char order) {
    if (other < node) {
        pair.nodes.first = other;
        pair.nodes.second = node;
    } else {
        pair.nodes.first = node;
        pair.nodes.second = other;
    }
    pair.nodes.order = order;
}

static void SweepExtents(dwi::list<ISceneNode::SExtent> &extents, dwi::fast_vec<CScene::UNodePair> &pairs,
                         dwi::fast_vec<CScene::SExclusionEntry> &exclusions) {
    dwi::fast_vec<ISceneNode *> active;
    ISceneNode *storage[512];
    active.UseBuffer(storage, 512);
    dwi::list<ISceneNode::SExtent>::iterator it(0);
    for (it = extents.begin(); it != extents.end(); ++it) {
        ISceneNode *node = (*it).node;
        if ((int)node->GetCollisionId() == -1)
            continue;
        if ((*it).isBegin) {
            for (ISceneNode **p = active.begin(); p != active.end(); ++p) {
                unsigned char order = GetCollisionOrder((*p)->GetCollisionId(), node->GetCollisionId());
                if (order) {
                    CScene::SExclusionEntry key(*p, node, 0.0f);
                    if (FindEntry(exclusions.begin(), exclusions.end(), key) == exclusions.end()) {
                        CScene::UNodePair pair;
                        SetPair(pair, *p, node, order);
                        pairs.push_back(pair);
                    }
                }
            }
            active.push_back(node);
        } else {
            Erase(active, FindEntry(active.begin(), active.end(), node));
        }
    }
}
