// AI-assisted reconstruction from GR8E69. See docs/Bullets.md.
#include "Impact.h"
#include "Camera.h"
#include "CameraShake.h"
#include "CDBObject.h"
#include "Fiber.h"
#include "ScriptRuntime.h"
#include "WorldObject.h"

extern int g_bInMultiplayerMode;
extern "C" float sqrtf(float);

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void Difference(CVector3 &v, const CVector3 &to, const CVector3 &from) {
    v.x = to.x - from.x;
    v.y = to.y - from.y;
    v.z = to.z - from.z;
}

bool CImpact::Visit(ISceneNode &node) {
    if (&node == source || !node.GetScriptObject() || node.GetCollisionId() == -1)
        return false;
    CVector3 origin, target, delta;
    if (g_bInMultiplayerMode) {
        IMovingSceneNode *other = node.AsMovingNode();
        IMovingSceneNode *attacker = source->AsMovingNode();
        if (!other || !attacker || other->AsAnimatedPlayerObject() || attacker->AsAnimatedPlayerObject())
            return false;
        CVector3 forward;
        if (source->AsPlayerObject()) {
            CPlayerObject *player = source->AsPlayerObject();
            ((CCamera *)&player->clip)->GetForward(forward);
            ((CCamera *)&player->clip)->GetPosition(origin);
        } else {
            source->GetForward(forward);
            source->GetPosition(origin);
            origin += CVector3(0.0f, 0.0f, 0.75f);
        }
        if (node.AsPlayerObject()) {
            ((CCamera *)&node.AsPlayerObject()->clip)->GetPosition(target);
            target -= CVector3(0.0f, 0.0f, 0.5f);
        } else {
            node.GetPosition(target);
            target += CVector3(0.0f, 0.0f, 0.75f);
        }
        Difference(delta, target, origin);
        CVector3 direction(delta);
        Normalize(direction);
        CVector3 horizontal(direction);
        horizontal.z = forward.z;
        Normalize(horizontal);
        if (Dot(direction, horizontal) <= 0.7f)
            return false;
        direction.z = forward.z;
        Normalize(direction);
        if (!(Dot(direction, forward) >= 0.85f))
            return false;
    } else if (node.GetScriptObject()) {
        if (node.AsSoldierObject() && source->AsSoldierObject()) {
            int targetTeam = 255, sourceTeam = 255;
            BSObject *targetScript = (BSObject *)node.GetScriptObject();
            if (targetScript && targetScript->nativeObject && node.GetAIObject())
                targetTeam = node.GetAIObject()->team;
            BSObject *sourceScript = (BSObject *)source->GetScriptObject();
            if (sourceScript && sourceScript->nativeObject)
                sourceTeam = source->GetAIObject()->team;
            if (targetTeam != 255 && sourceTeam != 255 && (sourceTeam == targetTeam || targetTeam == 0))
                return false;
        }
        CVector3 forward;
        if (source->AsPlayerObject()) {
            if (node.AsSoldierObject() && node.GetAIObject() && !node.GetAIObject()->team)
                return false;
            CPlayerObject *player = source->AsPlayerObject();
            ((CCamera *)&player->clip)->GetForward(forward);
            ((CCamera *)&player->clip)->GetPosition(origin);
        } else {
            if (source->AsSoldierObject() && node.AsStaticObject())
                return false;
            source->GetForward(forward);
            source->GetPosition(origin);
            origin += CVector3(0.0f, 0.0f, 0.75f);
        }
        if (node.AsSoldierObject() || node.AsPlayerObject()) {
            node.GetPosition(target);
            target += CVector3(0.0f, 0.0f, 0.75f);
            Difference(delta, target, origin);
            CVector3 direction(delta);
            Normalize(direction);
            direction.z = forward.z;
            Normalize(direction);
            if (!(Dot(direction, forward) >= 0.85f))
                return false;
        } else {
            CVector3 start(origin), end(forward);
            Normalize(end);
            end *= 1.5f;
            end += start;
            CVolFiber probe(start, end);
            IVolume *volume = (IVolume *)node.GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
            CCollision collision;
            if (volume->TestCollision(probe, collision, false) != 2)
                return false;
            CVector3 step;
            Difference(step, end, start);
            step *= collision.depth;
            CVector3 hit(start);
            hit += step;
            target = hit;
            Difference(delta, target, origin);
        }
    }

    CLine3 line(origin, target);
    CVolFiber ray(line);
    IVolume *world = (IVolume *)((ISceneNode *)g_scene.world)->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
    {
        CCollision collision;
        if (world->TestCollision(ray, collision, true) == 2) {
            CDBTri *surface = (CDBTri *)collision.contacts->feature;
            if (!CSurfaceType::IsShootThru(surface->surface, surface->flags >= 0))
                return false;
        }
    }
    if (!(sqrtf(delta.LengthSquared()) >= distance)) {
        distance = sqrtf(delta.LengthSquared());
        closest = &node;
        point = target;
    }
    return false;
}
