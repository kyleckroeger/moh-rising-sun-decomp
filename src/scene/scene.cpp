// AI-assisted reconstruction from GR8E69 scene.cpp, with Medal of Honor: Frontline (CC0) as a semantic reference. See
// docs/SceneNode.md and docs/research/scene-constraints.md.
#include "DwiContainers.h"
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "CRC.h"
#include "SceneCollisions.h"
#include "DwiSceneSort.h"
#include "Bullet.h"
#include "CameraShake.h"
#include "CDBObject.h"
#include "DrawContext.h"
#include "HitByBulletInfo.h"
#include "Light.h"
#include "Projector.h"
#include "ScriptTimers.h"
#include "WorldObject.h"
#include <math.h>

void *BSEventGetEventMemoryBlock(unsigned int);
extern unsigned char g_theCollisionTable[1035];

// The shortest slice of time that Update simulates. Name inferred.
static const float MinTimeStep = 1.0f / 64.0f;

CScene::SExclusionEntry::SExclusionEntry(const ISceneNode *a, const ISceneNode *b, float v) {
    if ((unsigned int)a < (unsigned int)b) {
        low = a;
        high = b;
    } else {
        low = b;
        high = a;
    }
    value = v;
}

template <class T> static inline void Allocate(dwi::fast_vec<T> &v, int capacity) {
    if (v.owned && v.data)
        DWI_free(v.data);
    v.data = (T *)dwi::AllocateMemory(capacity * sizeof(T));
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
        CCollision *storage = (CCollision *)dwi::AllocateMemory(capacity * sizeof(CCollision));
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
      projectorCount(0), locked(0), playerCount(0), visibleLights(2), visibleShadows(0xdeadbeef),
      visibleProjectors(0xdeadbeef), pairs0(5), pairs1(6), exclusions(9), queue(10) {
    for (int i = 3; i >= 0; --i)
        players[i] = 0;
    Allocate(visibleLights, 20);
    Allocate(visibleShadows, 20);
    Allocate(visibleProjectors, 20);
    extents0.reserve(1024);
    extents1.reserve(1024);
    Allocate(pairs0, 2048);
    Allocate(pairs1, 2048);
    Reserve(collisions, 2048);
    Allocate(exclusions, 2048);
    Allocate(queue, 256);
}

void CScene::Shutdown() {
    while (firstNode)
        Remove(*firstNode);
    Reset();
}

void CScene::Reset() {
    while (firstNode)
        Remove(*firstNode);
    playerCount = 0;
    int count = 4;
    int i;
    for (i = count - 1; i >= 0; i--)
        players[i] = 0;
    firstNode = 0;
    lastNode = 0;
    world = 0;
    camera = 0;
    firstStaticObject = 0;
    lastStaticObject = 0;
    firstAnimObject = 0;
    lastAnimObject = 0;
    firstLight = 0;
    lastLight = 0;
    firstProjector = 0;
    lastProjector = 0;
    nodeCount = 0;
    staticObjectCount = 0;
    animObjectCount = 0;
    lightCount = 0;
    projectorCount = 0;
    visibleLights.clear();
    visibleProjectors.clear();
    visibleShadows.clear();
    extents0.clear();
    extents1.clear();
    pairs0.clear();
    pairs1.clear();
    collisions.Clear();
    exclusions.Clear();
    queue.Clear();
}

// Stand-in for a function the linker removed. Proven: a 1/64 in the pool before the constants of AddPlayer, which no
// surviving code reads. Guessed: everything else.
float RemovedFunction1() { return MinTimeStep; }

// Changes to the scene are applied now, or queued while it is locked.
void CScene::AddPlayer(CPlayerObject *player) {
    SModCommand command;
    command.function = &CScene::AddPlayer_now;
    command.arg0 = player;
    command.arg1 = 0;
    if (locked)
        queue.data[queue.count++] = command;
    else
        AddPlayer_now(command);
}

void CScene::SetWorld(CWorldObject *newWorld) {
    SModCommand command;
    command.function = &CScene::SetWorld_now;
    command.arg0 = newWorld;
    command.arg1 = 0;
    if (locked)
        queue.data[queue.count++] = command;
    else
        SetWorld_now(command);
}

void CScene::SetCamera(CCamera *camera) {
    SModCommand command;
    command.function = &CScene::SetCamera_now;
    command.arg0 = camera;
    command.arg1 = 0;
    if (locked)
        queue.data[queue.count++] = command;
    else
        SetCamera_now(command);
}

void CScene::SetSkyBox(CSkyBox *skyBox) {
    SModCommand command;
    command.function = &CScene::SetSkyBox_now;
    command.arg0 = skyBox;
    command.arg1 = 0;
    if (locked)
        queue.data[queue.count++] = command;
    else
        SetSkyBox_now(command);
}

void CScene::Add(ISceneNode &node, ISceneNode *) {
    SModCommand command;
    command.function = &CScene::AddNode_now;
    command.arg0 = &node;
    command.arg1 = 0;
    if (locked)
        queue.data[queue.count++] = command;
    else
        AddNode_now(command);
}

void CScene::Remove(ISceneNode &node) {
    SModCommand command;
    command.function = &CScene::RemoveNode_now;
    command.arg0 = &node;
    command.arg1 = 0;
    if (locked)
        queue.data[queue.count++] = command;
    else
        RemoveNode_now(command);
}

static inline void LinkNode(ISceneNode *&first, ISceneNode *&last, int &count, ISceneNode *node, ISceneNode *after) {
    // The original updates the tail on both paths, even for an insertion in mid-list.
    if (after) {
        ISceneNode *next = after->nextNode;
        after->nextNode = node;
        next->previousNode = node;
        node->previousNode = after;
        node->nextNode = next;
    } else {
        if (last)
            last->nextNode = node;
        node->previousNode = last;
        if (!first)
            first = node;
    }
    last = node;
    count++;
}

void CScene::AddPlayer_now(SModCommand &command) {
    ISceneNode *player = (ISceneNode *)command.arg0;
    ISceneNode *after = (ISceneNode *)command.arg1;
    for (int i = 0; i < playerCount; i++) {
        if (player == (ISceneNode *)players[i])
            return;
    }
    players[playerCount++] = (CPlayerObject *)player;
    LinkNode(firstNode, lastNode, nodeCount, player, after);
    AddNodeExtents(*player);
}

void CScene::SetWorld_now(SModCommand &command) {
    ISceneNode *node = (ISceneNode *)command.arg0;
    ISceneNode *after = (ISceneNode *)command.arg1;
    if (node != (ISceneNode *)world) {
        if (world) {
            ISceneNode *old = (ISceneNode *)world;
            ISceneNode *prev = old->previousNode;
            ISceneNode *next = old->nextNode;
            if (firstNode == old)
                firstNode = next;
            if (lastNode == old)
                lastNode = prev;
            if (prev)
                prev->nextNode = next;
            if (next)
                next->previousNode = prev;
            old->previousNode = 0;
            old->nextNode = 0;
            nodeCount--;
            RemoveNodeExtents(*(ISceneNode *)world);
        }
        if (node) {
            LinkNode(firstNode, lastNode, nodeCount, node, after);
            AddNodeExtents(*node);
        }
        world = (CWorldObject *)node;
    }
}

void CScene::SetCamera_now(SModCommand &command) {
    camera = (CCamera *)command.arg0;
}

void CScene::SetSkyBox_now(SModCommand &command) {
    CSkyBox *newSkyBox = (CSkyBox *)command.arg0;
    if (newSkyBox != skyBox)
        skyBox = newSkyBox;
}

void CScene::AddNode_now(SModCommand &command) {
    ISceneNode *node = (ISceneNode *)command.arg0;
    LinkNode(firstNode, lastNode, nodeCount, node, (ISceneNode *)command.arg1);
    CAnimObject *anim = node->AsAnimObject();
    CStaticObject *object = node->AsStaticObject();
    CLight *light = node->AsLight();
    CProjector *projector = node->AsProjector();
    if (anim) {
        CAnimObject *n = anim;
        if (lastAnimObject)
            lastAnimObject->nextAnim = n;
        n->previousAnim = lastAnimObject;
        if (!firstAnimObject)
            firstAnimObject = n;
        lastAnimObject = n;
        animObjectCount++;
    } else if (object) {
        CStaticObject *n = object;
        if (lastStaticObject)
            lastStaticObject->nextStatic = n;
        n->previousStatic = lastStaticObject;
        if (!firstStaticObject)
            firstStaticObject = n;
        lastStaticObject = n;
        staticObjectCount++;
    } else if (light) {
        CLight *n = light;
        if (lastLight)
            lastLight->nextLight = n;
        n->previousLight = lastLight;
        if (!firstLight)
            firstLight = n;
        lastLight = n;
        lightCount++;
    } else if (projector) {
        CProjector *n = projector;
        if (lastProjector)
            lastProjector->nextProjector = n;
        n->previousProjector = lastProjector;
        if (!firstProjector)
            firstProjector = n;
        lastProjector = n;
        projectorCount++;
    }
    if (!light)
        AddNodeExtents(*node);
}

void CScene::RemoveNode_now(SModCommand &command) {
    ISceneNode *node = (ISceneNode *)command.arg0;
    if (IsNodeInScene(node)) {
        ISceneNode *prev = node->previousNode;
        ISceneNode *next = node->nextNode;
        if (firstNode == node)
            firstNode = next;
        if (lastNode == node)
            lastNode = prev;
        if (prev)
            prev->nextNode = next;
        if (next)
            next->previousNode = prev;
        node->previousNode = 0;
        node->nextNode = 0;
        nodeCount--;
        CStaticObject *object = node->AsStaticObject();
        CAnimObject *anim = node->AsAnimObject();
        CLight *light = node->AsLight();
        CProjector *projector = node->AsProjector();
        if (anim) {
            CAnimObject *p = anim->previousAnim;
            CAnimObject *n = anim->nextAnim;
            if (firstAnimObject == anim)
                firstAnimObject = n;
            if (lastAnimObject == anim)
                lastAnimObject = p;
            if (p)
                p->nextAnim = n;
            if (n)
                n->previousAnim = p;
            anim->previousAnim = 0;
            anim->nextAnim = 0;
            animObjectCount--;
        } else if (object) {
            CStaticObject *p = object->previousStatic;
            CStaticObject *n = object->nextStatic;
            if (firstStaticObject == object)
                firstStaticObject = n;
            if (lastStaticObject == object)
                lastStaticObject = p;
            if (p)
                p->nextStatic = n;
            if (n)
                n->previousStatic = p;
            object->previousStatic = 0;
            object->nextStatic = 0;
            staticObjectCount--;
        } else if (light) {
            CLight *p = light->previousLight;
            CLight *n = light->nextLight;
            if (firstLight == light)
                firstLight = n;
            if (lastLight == light)
                lastLight = p;
            if (p)
                p->nextLight = n;
            if (n)
                n->previousLight = p;
            light->previousLight = 0;
            light->nextLight = 0;
            lightCount--;
        } else if (projector) {
            CProjector *p = projector->previousProjector;
            CProjector *n = projector->nextProjector;
            if (firstProjector == projector)
                firstProjector = n;
            if (lastProjector == projector)
                lastProjector = p;
            if (p)
                p->nextProjector = n;
            if (n)
                n->previousProjector = p;
            projector->previousProjector = 0;
            projector->nextProjector = 0;
            projectorCount--;
        }
        if (!light)
            RemoveNodeExtents(*node);
        SExclusionEntry *it = exclusions.Begin();
        while (it != exclusions.End()) {
            if (it->low == node || it->high == node)
                exclusions.Erase(it);
            else
                it++;
        }
    }
}

static inline int MotionPlaying(const CHierObject *object) { return object->flags.motionPlaying; }

template <class T> static inline T *FindEntry(T *first, T *last, const T &value) {
    for (; first != last; ++first) {
        if (*first == value)
            break;
    }
    return first;
}

// Records a node pair that must not collide. When a player is excluded from a moving object of collision id 23, the
// player's script object also receives event 40 with a bullet-hit record of maximum damage, zero if the player is
// invincible.
void CScene::ExcludeCollision(const ISceneNode &a, const ISceneNode &b, int value) {
    SExclusionEntry entry(&a, &b, (float)value);
    CPlayerObject *player = (CPlayerObject *)(a.AsPlayerObject() ? a.AsPlayerObject() : b.AsPlayerObject());
    if (player) {
        CHierObject *other = (CHierObject *)(b.AsHierObject() ? b.AsHierObject() : a.AsHierObject());
        if (other && ((ISceneNode *)other)->GetCollisionId() == 23) {
            bool moving = false;
            if (other->ScriptMoving() || other->ScriptRotating() || MotionPlaying(other))
                moving = true;
            if (moving || other->pathState > 1) {
                BS_STRUCT_HitByBulletInfo_struct *event = (BS_STRUCT_HitByBulletInfo_struct *)BSEventGetEventMemoryBlock(sizeof(BS_STRUCT_HitByBulletInfo_struct));
                event->bulletType = 0;
                event->damage = 2147483647.0f;
                event->source = 0;
                event->direction = 0;
                if (player->IsInvincible())
                    event->damage = 0.0f;
                BSObjectTriggerEvent((BSObject *)((ISceneNode *)player)->GetScriptObject(), 40, event, 0, false);
            }
        }
    }
    SExclusionEntry *found = FindEntry(exclusions.Begin(), exclusions.End(), entry);
    if (found == exclusions.End())
        exclusions.data[exclusions.count++] = entry;
}

// Drops a pair recorded by ExcludeCollision.
void CScene::IncludeCollision(const ISceneNode &a, const ISceneNode &b) {
    SExclusionEntry entry(&a, &b, 0.0f);
    SExclusionEntry *found = FindEntry(exclusions.Begin(), exclusions.End(), entry);
    if (found != exclusions.End())
        exclusions.Erase(found);
}

bool CScene::VisitAllStaticObjects(dwi::IVisitor<ISceneNode> &visitor) {
    for (CStaticObject *object = firstStaticObject; object; object = object->nextStatic) {
        if (visitor.Visit(*object))
            return true;
    }
    return false;
}

bool CScene::VisitAllLights(dwi::IVisitor<ISceneNode> &visitor) {
    for (CLight *light = firstLight; light; light = light->nextLight) {
        if (visitor.Visit(*light))
            return true;
    }
    return false;
}

bool CScene::VisitAllNodesInVolume(dwi::IVisitor<ISceneNode> &visitor,
                                 const IVolume &volume,
                                 ISceneNode::EVolumeType type, bool skipWorld) {
    ISceneNode *node = firstNode;
    for (; node; node = node->nextNode) {
        if (skipWorld && node->AsWorldObject())
            continue;
        CCollision collision;
        const IVolume *other = (const IVolume *)node->GetWorldBoundingVolume(type);
        bool overlaps;
        if (other) {
            overlaps = volume.TestCollision(*other, collision, false) != 1;
        } else {
            CVector3 position;
            node->GetPosition(position);
            overlaps = volume.TestCollision(position, collision, false) != 1;
        }
        if (overlaps && visitor.Visit(*node))
            return true;
    }
    return false;
}

// Stand-ins for removed functions. Proven: three more 1.0s between the constants of VisitAllNodesInVolume and Update,
// so three functions, as each has its own. Guessed: everything else; a CVector3 that starts as a position leaves one.
float RemovedFunction2() { return 1.0f; }
float RemovedFunction3() { return 1.0f; }
float RemovedFunction4() { return 1.0f; }

inline bool operator!=(const CScene::NodeIterator &a, const CScene::NodeIterator &b) { return a.node != b.node; }
inline void Next(CScene::NodeIterator &it) { it.node = it.node->nextNode; }

static inline const float &MinStep(const float &a, const float &b) {
    if (!(a <= b))
        return b;
    return a;
}

void CScene::Update(float dt) {
    static bool isCSFWarningEnabled = true;
    if (dt == 0.0f)
        return;
    if (!(dt <= 6.0f))
        dt = 6.0f;
    // A timer that expires here stays in the list until the next update.
    SExclusionEntry *entry = exclusions.Begin();
    while (entry != exclusions.End()) {
        if (entry->value == 0.0f) {
            exclusions.Erase(entry);
        } else {
            if (!(entry->value <= 0.0f)) {
                entry->value -= (int)dt;
                if (!(entry->value >= 0.0f))
                    entry->value = 0.0f;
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

    int count = (int)(dt * (1.0f / MinTimeStep)) + 1;
    float step = MinStep(dt, 1.0f);
    float current = 0.0f;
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
        if (slice < MinTimeStep)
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
        if (dt - end < MinTimeStep) {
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
        it.node->AttemptUpdate(0.0f);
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
    SModCommand *command = queue.data;
    while (command != queue.End()) {
        SModCommand current = *command++;
        (this->*current.function)(current);
    }
    queue.count = 0;
}

void CScene::Draw(CDrawContext &context, CFog &sceneFog) {
    context.sceneCamera = camera;
    context.fog = &sceneFog;
    context.visibleLists[0] = &visibleLights;
    context.visibleLists[1] = &visibleShadows;
    context.visibleLists[2] = &visibleProjectors;
    visibleLights.clear();
    visibleShadows.clear();
    visibleProjectors.clear();
    for (CLight *light = firstLight; light; light = light->nextLight) {
        if (light->IsVisible(context))
            visibleLights.push_back(light);
    }
    for (CProjector *projector = firstProjector; projector; projector = projector->nextProjector) {
        if (projector->enabled250 && projector->IsVisible(context))
            visibleProjectors.push_back(projector);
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
    return a.value < b.value || (a.value == b.value && a.isBegin && !b.isBegin);
}

// CScene::AddNodeExtents enters a node's begin and end extents on both sweep lists. RemoveNodeExtents
// takes them off again and clears the node's links to them.
void CScene::AddNodeExtents(ISceneNode &node) {
    ISceneNode::SExtent extent;
    extent.node = &node;
    extent.isBegin = 1;
    node.extentMinX = &*extents0.insert(extents0.end(), extent);
    extent.isBegin = 0;
    node.extentMaxX = &*extents0.insert(extents0.end(), extent);
    extent.isBegin = 1;
    node.extentMinY = &*extents1.insert(extents1.end(), extent);
    extent.isBegin = 0;
    node.extentMaxY = &*extents1.insert(extents1.end(), extent);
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
    dwi::list<ISceneNode::SExtent>::iterator it(0);
    ISceneNode::SExtent key;
    key.node = &node;
    key.isBegin = 1;
    it = Find(extents0.begin(), extents0.end(), key);
    if (it != extents0.end())
        extents0.erase(it);
    node.extentMinX = 0;
    key.isBegin = 0;
    it = Find(extents0.begin(), extents0.end(), key);
    if (it != extents0.end())
        extents0.erase(it);
    node.extentMaxX = 0;
    key.isBegin = 1;
    it = Find(extents1.begin(), extents1.end(), key);
    if (it != extents1.end())
        extents1.erase(it);
    node.extentMinY = 0;
    key.isBegin = 0;
    it = Find(extents1.begin(), extents1.end(), key);
    if (it != extents1.end())
        extents1.erase(it);
    node.extentMaxY = 0;
}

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

inline bool CmpNodePairs(const CScene::UNodePair &a, const CScene::UNodePair &b) {
    return b > a;
}

static inline void Link(dwi::list_node<ISceneNode::SExtent> *a, dwi::list_node<ISceneNode::SExtent> *b) {
    a->next = b;
    b->prev = a;
}

static inline void SortExtents(dwi::list<ISceneNode::SExtent> &list, bool (*less)(const ISceneNode::SExtent &, const ISceneNode::SExtent &)) {
    if (list.count > 1) {
        dwi::list<ISceneNode::SExtent>::iterator end = list.end();
        dwi::list<ISceneNode::SExtent>::iterator min = list.begin();
        dwi::list<ISceneNode::SExtent>::iterator it = min;
        for (; it != end; ++it)
            if (less(*it, *min))
                min = it;
        Link(min.node->prev, min.node->next);
        Link(min.node, list.head.next);
        Link(&list.head, min.node);

        // The first element is now a sentinel: insert each later node behind the last one not above it.
        for (++min; min != end; ++min) {
            it = min;
            do {
                --it;
            } while (less(*min, *it));
            if (it.node != min.node->prev) {
                Link(min.node->prev, min.node->next);
                Link(min.node, it.node->next);
                Link(it.node, min.node);
                min = it;
            }
        }
    }
}

void CScene::SweepAllExtents() {
    pairs0.clear();
    SortExtents(extents0, CmpExtents);
    SweepExtents(extents0, pairs0, exclusions);
    dwi::SortAll(pairs0.begin(), pairs0.end(), CmpNodePairs);
    pairs1.clear();
    SortExtents(extents1, CmpExtents);
    SweepExtents(extents1, pairs1, exclusions);
    dwi::SortAll(pairs1.begin(), pairs1.end(), CmpNodePairs);
}

static inline bool InvolvesBullet(const CScene::UNodePair &pair) {
    return pair.nodes.first->AsBullet() || pair.nodes.second->AsBullet();
}

struct BulletMatch {
    CBullet *bullet;
    BulletMatch(CBullet *b) : bullet(b) {}
    BulletMatch(const BulletMatch &other) : bullet(other.bullet) {}
    bool operator()(const CCollision &c) const { return bullet == c.first || bullet == c.second; }
};

static inline CollisionIter FindBullet(CollisionIter first, CollisionIter last, BulletMatch match) {
    CollisionIter it = first;
    while (it != last) {
        if (match(*it.p))
            goto found;
        ++it;
    }
found:
    return it;
}

static inline bool Empty(const CScene::SCollisionVec &v) { return v.Size() == 0; }

// The returned iterator is the new end. This caller only uses the side effect.
static inline CollisionIter Erase(CScene::SCollisionVec &collisions, CollisionIter it) {
    it = Copy(it.p + 1, collisions.End(), it);
    it.p->~CCollision();
    collisions.count--;
    return it;
}

int CScene::DetectFastCollisions(float dt) {
    collisions.Clear();
    SweepAllExtents();
    UNodePair *a = pairs0.begin();
    UNodePair *aEnd = pairs0.end();
    UNodePair *b = pairs1.begin();
    UNodePair *bEnd = pairs1.end();
    while (a != aEnd && b != bEnd) {
        if (*a == *b) {
            if (InvolvesBullet(*a)) {
                CCollision collision;
                collision.first = a->nodes.first;
                collision.second = a->nodes.second;
                collision.unknown_08 = dt;
                collision.unknown_10b = a->nodes.order > 1 ? a->nodes.order - 1 : 0;
                switch (collision.Test()) {
                case 1:
                    break;
                case 2: {
                    CBullet *bullet = ((ISceneNode *)collision.first)->AsBullet();
                    if (!bullet)
                        bullet = ((ISceneNode *)collision.second)->AsBullet();
                    float limit = bullet->field_b4;
                    if (!(collision.depth >= limit)) {
                        bullet->field_b4 = collision.depth;
                        SCollisionIter it(0);
                        it = FindBullet(collisions.Begin(), collisions.End(), BulletMatch(bullet));
                        if (it != collisions.End())
                            Erase(collisions, it);
                        collisions.PushBack(collision);
                    }
                    break;
                }
                }
            }
            a++;
            b++;
        } else {
            // The original second comparison reads the possibly advanced first cursor.
            if (*b > *a)
                a++;
            if (*a > *b)
                b++;
        }
    }
    return !Empty(collisions);
}

int CScene::DetectSlowCollisions(float dt) {
    collisions.Clear();
    SweepAllExtents();
    int result = 0;
    UNodePair *a = pairs0.begin();
    UNodePair *aEnd = pairs0.end();
    UNodePair *b = pairs1.begin();
    UNodePair *bEnd = pairs1.end();
    while (a != aEnd && b != bEnd) {
        if (*a == *b) {
            if (!InvolvesBullet(*a)) {
                CCollision collision;
                collision.first = a->nodes.first;
                collision.second = a->nodes.second;
                collision.unknown_08 = dt;
                collision.unknown_10b = a->nodes.order > 1 ? a->nodes.order - 1 : 0;
                bool passThru = false;
                if (((ISceneNode *)collision.first)->AsPlayerObject() || ((ISceneNode *)collision.first)->AsAnimObject() ||
                    ((ISceneNode *)collision.second)->AsPlayerObject() || ((ISceneNode *)collision.second)->AsAnimObject()) {
                    CCDBObject::DisablePassThru(true);
                    passThru = true;
                }
                int status = collision.Test();
                if (passThru)
                    CCDBObject::DisablePassThru(false);
                switch (status) {
                case 1:
                    break;
                case 2:
                    collisions.PushBack(collision);
                    result = 1;
                    break;
                }
            }
            a++;
            b++;
        } else {
            // The original second comparison reads the possibly advanced first cursor.
            if (*b > *a)
                a++;
            if (*a > *b)
                b++;
        }
    }
    return result;
}

CPlayerObject *CScene::GetPlayer(int index) const {
    return players[index];
}

CScene::NodeIterator CScene::GetNodesBegin() const {
    return NodeIterator(firstNode);
}

CScene::NodeIterator CScene::GetNodesEnd() const {
    return NodeIterator(0);
}

int CScene::IsNodeInScene(const ISceneNode *node) const {
    if (!node)
        return 0;
    if (firstNode == node)
        return 1;
    if (lastNode == node)
        return 1;
    if (node->nextNode)
        return 1;
    if (node->previousNode)
        return 1;
    return 0;
}

// Moves a node to the end of the node list.
void CScene::ReOrder(ISceneNode *, ISceneNode *node) {
    if (node) {
        Remove(*node);
        Add(*node, 0);
    }
}
