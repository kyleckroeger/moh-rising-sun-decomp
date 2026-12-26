// AI-assisted reconstruction from GR8E69: the AI's cover points. See docs/Behaviors.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AIBehavior.h"
#include "TriggerObject.h"
#include "SceneNode.h"
#include "CMatrix.h"
#include "AIFilterGlobal.h"
#include "ScriptRuntime.h"

extern "C" float sqrtf(float);
extern "C" float cosf(float);
void DebugMsg(const char *, ...);

static const float cosCoverPointEffectiveAngle = cosf(0.52359885f);

// Nothing calls the constructor, so the linker removed it. The file's startup function carries its name, which proves
// that it was here and first. Its body is unknown.
CCoverPoint::CCoverPoint() {}

void CCoverPoint::InitFlags() { *(unsigned int *)this &= 0xffff0000; }

int CCoverPoint::IsBlocked(const CVector3 &point) {
    CPlayerObject *player = g_scene.GetPlayer(0);
    CVector3 position;
    if (player) {
        ((ISceneNode *)player)->GetPosition(position);
        position -= point;
        if (sqrtf(position.LengthSquared()) < 3.0f)
            return 1;
    }
    return 0;
}

int CCoverPoint::IsOccupied() const { return occupied; }
int CCoverPoint::IsValid() const { return !invalid; }
int CCoverPoint::IsAvailable() const { return *((const unsigned short *)this + 1) == 0; }

int CCoverPoint::GetStyle() const {
    const TriggerObject *trigger = (const TriggerObject *)this;
    static int style_offset = trigger->GetFieldOffset("Style");
    return *(int *)trigger->GetData(style_offset);
}

int CCoverPoint::Team() const {
    const TriggerObject *trigger = (const TriggerObject *)this;
    static int team_offset = trigger->GetFieldOffset("Team");
    return *(int *)trigger->GetData(team_offset);
}

void CCoverPoint::GetModifiedPosition(CVector3 &position) const {
    CVector3 offset;
    ((const TriggerObject *)this)->GetPosition(position);
    GetDirectionVector(offset);
    switch (GetStyle()) {
    case 1: {
        offset *= 0.275f;
        position -= offset;
        offset *= 0.25f / 0.275f;
        float x = offset.x;
        offset.x = offset.y;
        offset.y = -x;
        position += offset;
        break;
    }
    case 2: {
        offset *= 0.275f;
        position -= offset;
        offset *= 0.25f / 0.275f;
        float x = offset.x;
        offset.x = -offset.y;
        offset.y = x;
        position += offset;
        break;
    }
    case 3:
        offset *= 1.0f;
        position -= offset;
        break;
    case 4:
    case 5:
        break;
    }
}

// Stand-in. Proven: the original's constant pool holds 1.0f, 1.5f and 0.8f here, and no surviving function uses them, so
// the linker removed one. Frontline's CoverPoint.cpp has CheckLineCollision, with these distances, at this place; the
// body is adapted from it.
int CCoverPoint::CheckLineCollision(const CVector3 &from, const CVector3 &to, CVector3 &out) const {
    if (!CAIFilterGlobal::CheckCollisionLineToEnvironment(from, to, 0, 0))
        return 1;
    CVector3 front;
    GetDirectionVector(front);
    int style = GetStyle();
    float side = 1.5f;
    if (style == 1 || style == 2)
        side = 0.8f;
    if (style != 2) {
        out.Set(from.x - front.y * side, from.y + front.x * side, from.z);
        if (!CAIFilterGlobal::CheckCollisionLineToEnvironment(out, to, 0, 0))
            return 2;
    }
    if (style != 1) {
        out.Set(from.x + front.y * side, from.y - front.x * side, from.z);
        if (!CAIFilterGlobal::CheckCollisionLineToEnvironment(out, to, 0, 0))
            return 2;
    }
    return 0;
}

int CCoverPoint::FlagAsOccupied() {
    if (IsOccupied())
        return 0;
    occupied = 1;
    return 1;
}

void CCoverPoint::FlagAsUnoccupied() { occupied = 0; }

void CCoverPoint::SetOutOfArea(bool value) {
    if (value)
        outOfArea = 1;
    else
        outOfArea = 0;
}

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

static inline void Normalize(CVector3 &delta) {
    float length = sqrtf(delta.LengthSquared());
    if (length != 0.0f)
        delta *= 1.0f / length;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float dot = a.x * b.x;
    dot += a.y * b.y;
    dot += a.z * b.z;
    return dot;
}

int CCoverPoint::ProvidesCover(const CVector3 &point, const CVector3 *target, const CAIObject *actor) const {
    if (point.DistanceSquaredXY(*target) < 25.0f)
        return 0;
    CVector3 direction;
    GetDirectionVector(direction);
    CVector3 delta;
    Subtract(delta, *target, point);
    Normalize(delta);
    if (Dot(delta, direction) < cosCoverPointEffectiveAngle)
        return 0;
    if (!actor)
        return 1;
    {
        float limit = point.DistanceSquaredXY(actor->physics.position);
        for (CAIObject *other = CAIObject::GetGlobalListStart(); other; other = other->nextGlobal) {
            if (other == actor || (other->team && other->team == actor->team))
                continue;
            if (actor->physics.position.DistanceSquared(other->physics.position) < 25.0f)
                return 0;
            float distance = point.DistanceSquaredXY(other->physics.position);
            if (distance < 25.0f || !(distance >= limit))
                return 0;
            Subtract(delta, other->physics.position, point);
            Normalize(delta);
            if (!(Dot(delta, direction) >= 0.0f) && distance < 100.0f)
                return 0;
        }
    }
    return 1;
}

void CCoverPoint::Invalidate() { invalid = 1; }

void CCoverPoint::GetDirectionVector(CVector3 &direction) const {
    CMatrix matrix;
    ((const TriggerObject *)this)->GetMatrix(matrix);
    direction = CVector3(matrix.row[1].x, matrix.row[1].y, matrix.row[1].z);
}

// Inferred setter: the original stores this z through the vector's saved address.
static inline void SetZ(CVector3 &v, float z) { v.z = z; }

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

CVector3 CCoverPoint::GetPeekLocation() {
    CVector3 offset, result;
    GetDirectionVector(offset);
    int style = GetStyle();
    if (style == 1) {
        float x = offset.x;
        offset.x = -offset.y;
        offset.y = x;
    } else if (style == 2) {
        float x = offset.x;
        offset.x = offset.y;
        offset.y = -x;
    } else if (style == 3 || style == 4 || style == 5) {
        offset.x = 0.0f;
        offset.y = 0.0f;
        SetZ(offset, 1.0f);
    }
    offset *= 0.8f;
    CVector3 point;
    GetModifiedPosition(point);
    Add(result, point, offset);
    result.z += 1.0f;
    return result;
}

void CCoverPoint::FixHeight() {
    TriggerObject *trigger = (TriggerObject *)this;
    static int auto_adjust_offset = trigger->GetFieldOffset("AutoAdjustToGround");
    const float range = 100.0f;
    const float clearance = 0.01f;
    const float minimum = 0.1f;
    if (!*(int *)trigger->GetData(auto_adjust_offset)) return;

    CVector3 position, below, above;
    trigger->GetPosition(position);
    below = position;
    below.z -= range;
    above = position;
    above.z += range;
    if (CAIFilterGlobal::GetCollisionDistLineToEnvironment(above, below, 0, 200.0f) == -1.0f) return;
    const CVector3 &origin = position;
    float z = origin.z;
    float distance = CAIFilterGlobal::GetCollisionDistLineToEnvironment(position, below, 0, range);
    if (distance == -1.0f) {
        float up = CAIFilterGlobal::GetCollisionDistLineToEnvironment(position, above, 0, range);
        if (up == -1.0f || up >= 1.0f) return;
        z += up + clearance;
        DebugMsg("Adjusting coverpoint %d up at %f %f %f to new z of %f\n",
                 trigger->scriptObject->queueIdentity, position.x, position.y, origin.z, z);
        trigger->SetPositionZ(z);
    } else if (!(distance <= minimum || distance >= 1.0f)) {
        z -= distance - clearance;
        DebugMsg("Adjusting coverpoint %d down at %f %f %f to new z of %f\n",
                 trigger->scriptObject->queueIdentity, position.x, position.y, origin.z, z);
        trigger->SetPositionZ(z);
    }
}
