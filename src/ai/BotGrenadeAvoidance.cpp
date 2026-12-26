// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "Bullet.h"
#include "AISplinePath.h"

extern "C" float sqrtf(float);
extern float GRENADE_BLAST_RADIUS;
extern float DIRECT_GRENADE_DIST;
extern CLine2 g_BorderLine;
bool ClipLineToBorderEdge(CAreaPathNode *, CVector3 &, CVector3 &, CAreaPathNode **);

// The thrown helper starts at +0x90. Its list head is at +0x30.
class CBulletFactory {
  public:
    unsigned char unknown00[0xc0];
    CThrownBullet *firstThrown;
};

extern CBulletFactory *g_pBulletFactory;

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void Cross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 tmp;
    tmp.Set(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
    out.Set(tmp.x, tmp.y, tmp.z);
}

void CBotObject::GrenadeCheck() {
    static float MIN_GRENADE_VELOCITY = 0.05f;
    CVector3 origin, point;
    float nearest = 99999.0f;
    grenadeDistanceSquared = -1.0f;
    ((ISceneNode *)this)->GetPosition(origin);
    // This scan follows the +0x1c link, distinct from the factory helper's +0xc0.
    for (CThrownBullet *bullet = g_pBulletFactory->firstThrown; bullet; bullet = (CThrownBullet *)bullet->nextNode) {
        if (bullet->type != 1) {
            if (bullet->type != 2)
                continue;
        }
        ((ISceneNode *)bullet)->GetPosition(point);
        float distance = point.DistanceSquared(origin);
        if (distance >= GRENADE_BLAST_RADIUS || distance >= nearest)
            continue;
        if (!(sqrtf(bullet->velocity.LengthSquared()) >= MIN_GRENADE_VELOCITY)) {
            grenadeDistanceSquared = distance;
            nearest = distance;
            grenadePosition = point;
            stationaryGrenade = 1;
        } else {
            if (bullet->properties->fuseFrames - bullet->field_b0 <= 55.0f - character.field44 * 45.0f)
                continue;
            CVector3 relative, direction, cross, forward;
            ((ISceneNode *)this)->GetForward(forward);
            Subtract(relative, origin, point);
            if (forward.x * relative.x + forward.y * relative.y >= 0.0f)
                continue;
            Subtract(relative, origin, point);
            ((ISceneNode *)bullet)->GetForward(direction);
            Cross(cross, relative, direction);
            float length = sqrtf(relative.LengthSquared());
            if (length == 0.0f || sqrtf(cross.LengthSquared()) / length >= DIRECT_GRENADE_DIST)
                continue;
            grenadeDistanceSquared = distance;
            nearest = distance;
            grenadePosition = point;
            stationaryGrenade = 0;
        }
    }
}

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void NormalizeXY(CVector3 &v) {
    v.z = 0.0f;
    float length = sqrtf(v.LengthSquaredXY());
    if (length != 0.0f)
        v *= 1.0f / length;
}

int CBotObject::AvoidGrenade(CVector3 &direction) {
    static float MinDist = 1.0f;
    static float repulse = 36.0f;
    float distance = grenadeDistanceSquared;
    if (!(distance < 0.0f)) {
        SetMoveState((eBotMoveState)2);
        CVector3 grenade, origin;
        ((ISceneNode *)this)->GetPosition(origin);
        grenade = grenadePosition;
        CVector3 toward;
        Subtract(toward, grenade, origin);
        if (toward.x * direction.x + toward.y * direction.y < 0.0f)
            return 0;
        if (FollowingAStar() && !avoidingGrenade)
            AStarAvoid(direction);
        CVector3 away(-toward.x, -toward.y, -toward.z);
        if (FollowingAStar()) {
            CVector3 next;
            if (aiObject->areaPathFinding.GetNextWalkToPos(next) && DirectPathOK(next))
                aiObject->areaPathFinding.SkipCurrentNode();
            if (avoidanceSide) {
                CVector3 side(-direction.y, direction.x, 0.0f);
                if (avoidanceSide < 0) {
                    side.x = -side.x;
                    side.y = -side.y;
                    side.z = -side.z;
                }
                side *= 2.0f;
                if (!(away.x * side.x + away.y * side.y >= MinDist))
                    direction += side;
            }
        }
        if (!avoidanceSide) {
            if (!(grenadeDistanceSquared >= 9.0f) && stationaryGrenade)
                return 0;
            if (!(grenadeDistanceSquared <= 36.0f)) {
                direction.Zero();
                SetMoveState((eBotMoveState)0);
                return 1;
            }
        }
        Normalize(away);
        away *= repulse;
        CVector3 step;
        step.Set(direction.x * distance, direction.y * distance, direction.z * distance);
        Add(direction, step, away);
        NormalizeXY(direction);
        CVector3 end, delta;
        delta.Set(direction.x * 0.5f, direction.y * 0.5f, direction.z * 0.5f);
        Add(end, origin, delta);
        CAreaPathNode *node;
        if (ClipLineToBorderEdge((CAreaPathNode *)GetCurrentPathNode(), origin, end, &node)) {
            avoidanceSide = 0;
            CVector3 a(g_BorderLine.start.x, g_BorderLine.start.y, 0.0f);
            CVector3 b(g_BorderLine.end.x, g_BorderLine.end.y, 0.0f);
            a -= origin;
            b -= origin;
            if (!(a.x * toward.x + a.y * toward.y > 0.0f)) {
                NormalizeXY(a);
                direction = a;
            } else {
                NormalizeXY(b);
                direction = b;
            }
        }
        return 1;
    }
    return 0;
}
