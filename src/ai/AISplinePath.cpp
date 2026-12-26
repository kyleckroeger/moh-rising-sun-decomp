// AI-assisted reconstruction from GR8E69: patrol paths as cubic splines. The points where a path is broken down, the
// spline segments and their generation, walking along a path, the manager that owns a level's paths, and the AI module
// that walks one. Member names and parameter roles are descriptive. See docs/Paths.md and docs/Behaviors.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AISplinePath.h"
#include <math.h>
#include "ScriptTimers.h"
#include "AITargeting.h"

CAISplinePathBreakdownPoint::CAISplinePathBreakdownPoint() {}
CAISplinePathBreakdownPoint::~CAISplinePathBreakdownPoint() {}

// Stand-in. Proven: the original's constant pool has a 1.0f and then a 0.0f here, and no surviving function uses them, so
// the linker removed one. Its name and body are unknown.
static void RemovedFunction(float *out) {
    out[0] = 1.0f;
    out[1] = 0.0f;
}

bool CAISplinePathBreakdownPoint::WasCrossedDistance(const CVector3 &point, float *previous) {
    float distance = position.DistanceSquaredXY(point);
    if (!(distance > 16.0f)) {
        if (distance <= 0.25f || !(distance <= *previous))
            return true;
    }
    *previous = distance;
    return false;
}

CAISplinePathSegment::CAISplinePathSegment() {}
CAISplinePathSegment::~CAISplinePathSegment() {}

static inline void Scale(CVector3 &out, const CVector3 &v, float t) {
    out.x = v.x * t;
    out.y = v.y * t;
    out.z = v.z * t;
}
void CAISplinePathSegment::Set(float step, const CVector3 &a, const CVector3 &b, const CVector3 &c, const CVector3 &d) {
    parameterStep = step;
    cubic = a;
    quadratic = b;
    linear = c;
    constant = d;
}
void CAISplinePathSegment::Expand(float t, CVector3 &out) {
    Scale(out, cubic, t);
    out += quadratic;
    out *= t;
    out += linear;
    out *= t;
    out += constant;
}
void CAISplinePathSegment::ExpandDerivative(float t, CVector3 &out) {
    Scale(out, cubic, t * 1.5f);
    out += quadratic;
    out *= t * 2.0f;
    out += linear;
}
void CAISplinePathSegment::ExpandSecondDerivative(float t, CVector3 &out) {
    Scale(out, cubic, t * 3.0f);
    out += quadratic;
    out *= 2.0f;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

static inline const float &Min(const float &a, const float &b) {
    if (!(a >= b))
        return a;
    return b;
}

float CAISplinePathSegment::GetClosestParameter(float start, const CVector3 &point) {
    CVector3 offset, tangent, acceleration;
    float t = start;
    for (int i = 0; i < 8; ++i) {
        Expand(t, offset);
        offset -= point;
        ExpandDerivative(t, tangent);
        ExpandSecondDerivative(t, acceleration);
        float slope = Dot(offset, tangent);
        float curvature = Dot(tangent, tangent) + Dot(offset, acceleration);
        if (__builtin_fabsf(curvature) <= __builtin_fabsf(slope * 0.0001f))
            break;
        float next = t - slope / curvature;
        if (!(__builtin_fabsf(next - t) >= parameterStep * 0.125f)) {
            if (next < start || next >= 1.0f)
                break;
            return next;
        }
        t = next;
    }

    // Fall back to a bounded scan when the Newton step fails.
    Expand(start, offset);
    offset -= point;
    float best = start;
    float distance = Dot(offset, offset);
    float end = Min(parameterStep + 1.0f, start + parameterStep * 16.0f);
    t = start + parameterStep;
    if (t >= end)
        return best;
    do {
        Expand(t, offset);
        offset -= point;
        float d = Dot(offset, offset);
        if (!(d >= distance)) {
            distance = d;
            best = t;
        }
        t += parameterStep;
    } while (t < end);
    return best;
}

CAISplinePath::CAISplinePath() {}
CAISplinePath::~CAISplinePath() { delete[] segments; segments = 0; }

inline void *operator new[](unsigned int n, const char *label) { return DWI_alloc(label, n, 1024); }

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

void CAISplinePath::GenerateTestSplinePath(const CAISplinePathManager &manager, unsigned int count,
                                           const PropVec3 *points, bool reverse) {
    CVector3 *p = (CVector3 *)manager.buffer08;
    float *weight = (float *)manager.buffer0c;
    CVector3 *delta = (CVector3 *)manager.buffer10;
    CVector3 *tangent = (CVector3 *)manager.buffer14;
    unsigned int n = count - 1;
    unsigned int i;
    CVector3 d, c, b, a;
    lastSegment = n;
    segments = new ("source/ai_core/AI_side/AISplinePath.cpp:379") CAISplinePathSegment[count];
    if (reverse) {
        for (i = 0; i < count; ++i) {
            const PropVec3 &src = points[count - i - 1];
            p[i].x = src.x;
            p[i].y = src.y;
            p[i].z = src.z;
        }
    } else {
        for (i = 0; i < count; ++i) {
            p[i].x = points[i].x;
            p[i].y = points[i].y;
            p[i].z = points[i].z;
        }
    }

    // Solve the tridiagonal system for the knot tangents.
    weight[0] = 0.5f;
    for (i = 1; i < n; ++i)
        weight[i] = 1.0f / (4.0f - weight[i - 1]);
    weight[n] = 1.0f / (2.0f - weight[n - 1]);
    Subtract(delta[0], p[1], p[0]);
    delta[0] *= 3.0f * weight[0];
    for (i = 1; i < n; ++i) {
        Subtract(delta[i], p[i + 1], p[i - 1]);
        delta[i] *= 3.0f;
        delta[i] -= delta[i - 1];
        delta[i] *= weight[i];
    }
    Subtract(delta[n], p[n], p[n - 1]);
    delta[n] *= 3.0f;
    delta[n] -= delta[n - 1];
    delta[n] *= weight[n];
    tangent[n] = delta[n];
    for (i = n - 1; i != (unsigned int)-1; --i) {
        Scale(tangent[i], tangent[i + 1], -weight[i]);
        tangent[i] += delta[i];
    }

    CVector3 zero;
    zero.Zero();
    for (i = 0; i < n; ++i) {
        d = p[i];
        c = tangent[i];
        Subtract(b, p[i + 1], p[i]);
        b *= 3.0f;
        CVector3 tmp;
        Scale(tmp, tangent[i], 2.0f);
        tmp += tangent[i + 1];
        b -= tmp;
        Subtract(a, p[i], p[i + 1]);
        a *= 2.0f;
        a += tangent[i];
        a += tangent[i + 1];

        float speed = Dot(a, a) * 1.8f + 3.0f * Dot(a, b) + 2.0f * Dot(a, c) +
                      Dot(b, b) * 1.33333325f + 2.0f * Dot(b, c) + Dot(c, c);
        if (!(speed >= 1.0f)) {
            Subtract(c, p[i + 1], p[i]);
            segments[i].Set(0.25f, zero, zero, c, d);
        } else {
            float step = 0.25f / sqrtf(speed);
            segments[i].Set(step, a, b, c, d);
        }
    }
    segments[n].Set(0.25f, zero, zero, tangent[n], p[n]);
    for (i = 0; i < count; ++i)
        segments[i].next = &segments[i + 1];
    segments[n].next = 0;
}

void CAISplinePath::GetLastPoint(CVector3 *out) { segments[lastSegment].Expand(0.0f, *out); }

CAISplinePathTraversal::CAISplinePathTraversal() : state(0), path(0) {}
CAISplinePathTraversal::~CAISplinePathTraversal() {}
float CAISplinePathTraversal::GetCurrentParameterValue(float t, const CVector3 &point) {
    return segment->GetClosestParameter(t, point);
}

void CAISplinePathTraversal::MakeModifiedNextPoint() {
    float t = parameter + segment->parameterStep * 4.0f;
    if (!(t <= 1.0f)) {
        CVector3 direction;
        parameter = 1.0f;
        segment->Expand(1.0f, nextPoint.position);
        GetCurrentDerivative(&direction);
        float length = sqrtf(direction.LengthSquared());
        if (length != 0.0f) direction *= 1.0f / length;
        direction *= 0.25f;
        nextPoint.position += direction;
    } else {
        segment->Expand(t, nextPoint.position);
    }
}

void CAISplinePathTraversal::SetupNextSegmentForward(const CVector3 &point) {
    float t = GetCurrentParameterValue(0.0f, point);
    while (t < 0.0f || t > 1.0f) {
        ++segmentIndex;
        ++segment;
        t = GetCurrentParameterValue(0.0f, point);
    }
    parameter = t;
    segment->Expand(t, nextPoint.position);
    MakeModifiedNextPoint();
}
void CAISplinePathTraversal::PrepareForTraversalForward(CAISplinePath *newPath, bool useAStar, CAIAreaPathFinding *finder) {
    path = newPath;
    segmentIndex = 0;
    segment = newPath->segments;
    parameter = 0.0f;
    segment->Expand(parameter, nextPoint.position);
    if (useAStar && finder->SetupAStarPathWalkForPatrol(nextPoint.position)) state = 2;
    else state = 1;
    previousDistanceSquared = 3.4028234663852886e38f;
}
void CAISplinePathTraversal::RestartForwardTraversal(CAIAreaPathFinding *finder) {
    PrepareForTraversalForward(path, true, finder);
}

void CAISplinePathTraversal::ContinueTraversalForwardAStar(CAIPhysics *physics, CAIAreaPathFinding *finder) {
    if (!(nextPoint.position.DistanceXY(physics->position) <= 1.5f)) {
        if (finder->SetupAStarPathWalkForPatrol(nextPoint.position)) state = 2;
        else state = 1;
        previousDistanceSquared = 3.4028234663852886e38f;
    } else if (state == 2) {
        state = 4;
    }
}

void CAISplinePathTraversal::GetNextPointForward(const CVector3 &position, const CVector3 &direction, CVector3 *out, BSObject *object, CAISplinePathModule *, CAIAreaPathFinding *finder) {
    bool crossed = true;
    if (state == 7) {
        CVector3 point(position);
        point += direction;
        *out = point;
        if (object) BSObjectTriggerEvent(object, 53, 0, 0, true);
        return;
    }
    if (state == 5 || state == 6) {
        GetFinalPointForward(&nextPoint.position);
        if (nextPoint.WasCrossedDistance(position, &previousDistanceSquared)) {
            state = 7;
            if (object) BSObjectTriggerEvent(object, 53, 0, 0, true);
        }
    } else {
        if (state == 1 || state == 2) crossed = nextPoint.WasCrossedDistance(position, &previousDistanceSquared);
        if (crossed) {
            float t = GetCurrentParameterValue(parameter, position);
            if (!(t < 0.0f)) parameter = t;
            if (!(parameter < 1.0f)) {
                if (segmentIndex >= path->lastSegment - 1) {
                    segmentIndex = path->lastSegment - 1;
                    segment = &path->segments[segmentIndex];
                    previousDistanceSquared = 3.4028234663852886e38f;
                    if (state == 2 || state == 4) state = 6;
                    else if (state == 1 || state == 3) state = 5;
                    GetFinalPointForward(&nextPoint.position);
                } else {
                    if (object) BSObjectTriggerEvent(object, 163, 0, 0, true);
                    ++segmentIndex;
                    ++segment;
                    SetupNextSegmentForward(position);
                }
            } else {
                if (state == 1) {
                    if (object) BSObjectTriggerEvent(object, 52, 0, 0, true);
                    state = 3;
                } else if (state == 2) {
                    if (object) BSObjectTriggerEvent(object, 52, 0, 0, true);
                    state = 4;
                }
                segment->Expand(parameter, nextPoint.position);
                MakeModifiedNextPoint();
            }
        }
    }
    if (state == 2) {
        finder->UpdateAStarPathWalk();
        *out = finder->locomotion->GetCurrentObjectivePosition();
    } else {
        out->Set(nextPoint.position.x, nextPoint.position.y, nextPoint.position.z);
    }
}

void CAISplinePathTraversal::GetFinalPointForward(CVector3 *point) { path->GetLastPoint(point); }
void CAISplinePathTraversal::GetCurrentDerivative(CVector3 *point) { segment->ExpandDerivative(1.0f, *point); }

CAISplinePathManager::CAISplinePathManager(unsigned int count) {
    pathCount = count * 2;
    paths = new ("source/ai_core/AI_side/AISplinePath.cpp:1187") CAISplinePath[pathCount];
    buffer08 = 0;
    buffer0c = 0;
    buffer10 = 0;
    buffer14 = 0;
}
CAISplinePathManager::~CAISplinePathManager() {
    delete[] paths;
    paths = 0;
}
void CAISplinePathManager::AllocateGenerateBuffers() {
    buffer08 = DWI_alloc(0, 16384, 256);
    buffer0c = DWI_alloc(0, 4096, 256);
    buffer10 = DWI_alloc(0, 16384, 256);
    buffer14 = DWI_alloc(0, 16384, 256);
}
void CAISplinePathManager::FreeGenerateBuffers() {
    DWI_free(buffer08);
    DWI_free(buffer0c);
    DWI_free(buffer10);
    DWI_free(buffer14);
    buffer08 = 0;
    buffer0c = 0;
    buffer10 = 0;
    buffer14 = 0;
}
void CAISplinePathManager::GenerateSplinePath(unsigned int index, unsigned int id, unsigned int count, const PropVec3 *points) {
    paths[index].GenerateTestSplinePath(*this, count, points, false);
    paths[index].id = id;
    index += pathCount / 2;
    paths[index].GenerateTestSplinePath(*this, count, points, true);
    paths[index].id = id + 0x1000000;
}

CAISplinePathModule::CAISplinePathModule(CAIPhysics *movement, CAIAreaPathFinding *areas,
                                         CAILocomotion *walking, BSObject *script) {
    areaPathFinding = areas;
    locomotion = walking;
    physics = movement;
    scriptObject = script;
    walking->RegisterWalkType(this);
}

void CAISplinePathModule::StartSplinePathWalkForward(CAISplinePath *path) {
    StopSplinePathWalk();
    areaPathFinding->StopAStarPathWalk();
    traversal.PrepareForTraversalForward(path, true, areaPathFinding);
    locomotion->walkType = 1;
    WalkNextSplinePathPoint();
}
void CAISplinePathModule::WalkNextSplinePathPoint() {
    CVector3 point;
    traversal.GetNextPointForward(physics->position, physics->axes.axis1, &point, scriptObject, this, areaPathFinding);
    locomotion->objectivePosition = point;
}
void CAISplinePathModule::StopSplinePathWalk() { locomotion->walkType = 0; }
void CAISplinePathModule::ContinueSplinePathWalk() {
    switch (traversal.state) {
    case 2: case 4: case 6:
        traversal.ContinueTraversalForwardAStar(physics, areaPathFinding);
        // Fall through to resume spline walking after A-star setup.
    case 1: case 3: case 5:
        locomotion->walkType = 1;
        break;
    }
}
void CAISplinePathModule::LoopSplinePathWalk() {
    StopSplinePathWalk();
    areaPathFinding->StopAStarPathWalk();
    traversal.RestartForwardTraversal(areaPathFinding);
    locomotion->walkType = 1;
    WalkNextSplinePathPoint();
}
int CAISplinePathModule::GetWalkType() { return 1; }
void CAISplinePathModule::StopWalk() { StopSplinePathWalk(); }
