// AI-assisted reconstruction from GR8E69: a collision's contacts, the test of two volumes, and the constraints that keep a
// moving object out of what it touched. See docs/Collision.md and docs/research/scene-constraints.md.
#include "DwiContainers.h"
#include "profile.h"
#include <map>
#include "CRC.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "Volume.h"
#include "SceneNode.h"
#include "CollisionConstraints.h"
#include "DwiSceneSort.h"
#include "CMatrix.h"

float LARGEST_MOVE_PER_TICK = 0.15f;
extern const float COLLISION_TOLERANCE = 0.01f;
static SClsnContact g_aClsnContacts[300];
SClsnContactPool CCollision::ms_contactPool(300, g_aClsnContacts);

CCollision::CCollision()
    : first(0), second(0), unknown_08(-1.0f), depth(1.0f), lineTest(0), unknown_10a(0), unknown_10b(0), unknown_10c(0),
      unknown_10d(0), separationOffset(0.0f), result(0), contacts(0), contactCount(0) {}

CCollision::CCollision(const CCollision &other)
    : first(other.first), second(other.second), unknown_08(other.unknown_08), depth(other.depth),
      lineTest(other.lineTest), unknown_10a(other.unknown_10a), unknown_10b(other.unknown_10b),
      unknown_10c(other.unknown_10c), unknown_10d(other.unknown_10d), separationOffset(0.0f), result(other.result),
      contacts(0), contactCount(0) {
    for (const SClsnContact *contact = other.contacts; contact; contact = contact->next)
        AddContact(*contact);
    separationOffset = other.separationOffset;
}

CCollision::~CCollision() {
    while (contacts) {
        SClsnContact *next = contacts->next;
        ms_contactPool.Free(contacts);
        contacts = next;
        contactCount--;
    }
}

CCollision &CCollision::operator=(const CCollision &other) {
    if (&other != this) {
        while (contacts) {
            SClsnContact *next = contacts->next;
            ms_contactPool.Free(contacts);
            contacts = next;
        }
        contacts = 0;
        contactCount = 0;
        first = other.first;
        second = other.second;
        unknown_08 = other.unknown_08;
        depth = other.depth;
        lineTest = other.lineTest;
        unknown_10a = other.unknown_10a;
        unknown_10b = other.unknown_10b;
        unknown_10c = other.unknown_10c;
        unknown_10d = other.unknown_10d;
        separationOffset = 0.0f;
        result = other.result;
        for (const SClsnContact *contact = other.contacts; contact; contact = contact->next)
            AddContact(*contact);
        separationOffset = other.separationOffset;
    }
    return *this;
}

CCollision &CCollision::operator+=(const CCollision &other) {
    result = other.result;
    if (!(unknown_08 <= other.unknown_08))
        unknown_08 = other.unknown_08;
    if (!(depth <= other.depth))
        depth = other.depth;
    float savedOffset = separationOffset;
    separationOffset = 0.0f;
    for (const SClsnContact *contact = other.contacts; contact; contact = contact->next)
        AddContact(*contact);
    separationOffset = savedOffset;
    return *this;
}

void CCollision::AddContact(const SClsnContact &contact) {
    SClsnContact *copy = ms_contactPool.Allocate();
    if (copy) {
        copy->separation = contact.separation + separationOffset;
        copy->normal = contact.normal;
        copy->position = contact.position;
        copy->feature = contact.feature;
        copy->subVolume = contact.subVolume;
        copy->next = contacts;
        contacts = copy;
        contactCount++;
    }
}

void CCollision::SwapOrder() {
    void *swap = first;
    first = second;
    second = swap;
}

// Pads both volumes' radii by LARGEST_MOVE_PER_TICK while testing.
EClsnState CCollision::Test() {
    static int isCSFWarningEnabled = 1;
    int kinds[3] = {0, 1, 2};
    int kind = kinds[unknown_10b];
    IVolume *firstVolume = (IVolume *)((ISceneNode *)first)->GetWorldBoundingVolume((ISceneNode::EVolumeType)kind);
    IVolume *secondVolume = (IVolume *)((ISceneNode *)second)->GetWorldBoundingVolume((ISceneNode::EVolumeType)kind);
    separationOffset = 0.0f;
    float firstRadius = firstVolume->GetRadius();
    firstVolume->SetRadius(firstRadius + LARGEST_MOVE_PER_TICK);
    float secondRadius = secondVolume->GetRadius();
    secondVolume->SetRadius(secondRadius + LARGEST_MOVE_PER_TICK);
    if (!(firstVolume->GetRadius() <= LARGEST_MOVE_PER_TICK)) {
        separationOffset += LARGEST_MOVE_PER_TICK;
        unknown_10c = 1;
    } else {
        unknown_10c = 0;
    }
    if (!(secondVolume->GetRadius() <= LARGEST_MOVE_PER_TICK)) {
        separationOffset += LARGEST_MOVE_PER_TICK;
        unknown_10d = 1;
    } else {
        unknown_10d = 0;
    }
    int state = 0;
    if (unknown_10a) {
        state = firstVolume->TestCollision(*secondVolume, *this, false);
    } else {
        int tested = firstVolume->TestCollision(*secondVolume, *this, true);
        if (tested > 0)
            state = tested;
        switch (tested) {
        case 1:
            lineTest = 0;
            break;
        case 2:
            if (lineTest)
                unknown_08 *= depth;
            break;
        }
        isCSFWarningEnabled = 1;
    }
    firstVolume->SetRadius(firstRadius);
    secondVolume->SetRadius(secondRadius);
    return (EClsnState)state;
}

void CCollision::ClearContacts() {
    while (contacts) {
        SClsnContact *next = contacts->next;
        ms_contactPool.Free(contacts);
        contacts = next;
        contactCount--;
    }
}

// Stand-in, from Frontline's collision.cpp: a 1.0f lies here in the pool, between the constants of Test and AddConstraints.
void CCollision::Reset() {
    result = 0;
    depth = 1.0f;
    ClearContacts();
}

static bool CompareConstraints(const SClsnConstraint &a, const SClsnConstraint &b) {
    return a.separation < b.separation;
}

static inline void FlipNormal(CVector3 &normal) {
    normal.x = -normal.x;
    normal.y = -normal.y;
    normal.z = -normal.z;
}

bool CClsnConstraintsBase::AddConstraints(Constraints &out, const CCollision &collision, bool flip) {
    for (const SClsnContact *contact = collision.contacts; contact; contact = contact->next) {
        CVector3 normal(contact->normal);
        if (flip)
            FlipNormal(normal);
        SClsnConstraint constraint(normal, contact->separation);
        if (out.count >= out.capacity)
            return false;
        SClsnConstraint copy;
        copy = constraint;
        out.push_back(copy);
    }
    return true;
}

static inline bool Full(const dwi::fast_vec<CClsnConstraintsBase::ActorContact> &actors) {
    return actors.count >= actors.capacity;
}

bool CClsnConstraintsBase::AddConstraints(const CCollision &collision, bool flip) {
    if (flip ? (((ISceneNode *)collision.second)->AsSoldierObject() || ((ISceneNode *)collision.second)->AsPlayerObject())
             : (((ISceneNode *)collision.first)->AsSoldierObject() || ((ISceneNode *)collision.first)->AsPlayerObject())) {
        ActorContact contact;
        contact.actor = (ISceneNode *)(flip ? collision.second : collision.first);
        contact.type = collision.unknown_10b;
        if (Full(actors))
            return false;
        actors.push_back(contact);
        return AddConstraints(second, collision, flip);
    }
    return AddConstraints(first, collision, flip);
}

static inline void ClearPoint(CVector3 &p) {
    p.x = 0.0f;
    p.y = 0.0f;
    p.z = 0.0f;
    p.w = 1.0f;
}

static inline void AddPoint(CVector3 &p, CVector3 v) {
    p.x += v.x;
    p.y += v.y;
    p.z += v.z;
    p.w = 1.0f;
}

struct ConstraintBasis {
    CVector3 right, front, up;
    float rightWeight, frontWeight, upWeight;

    static inline float Project(const CVector3 &v, const CVector3 &axis) {
        float d = v.x * axis.x;
        d += v.y * axis.y;
        d += v.z * axis.z;
        return d;
    }
    void Apply(CVector3 &v, CVector3 &position) const {
        float rightPart = rightWeight * Project(v, right);
        float frontPart = frontWeight * Project(v, front);
        float upPart = upWeight * Project(v, up);
        CVector3 x(right);
        x *= rightPart;
        CVector3 y(front);
        y *= frontPart;
        CVector3 z(up);
        z *= upPart;
        v.x = x.x + y.x + z.x;
        v.y = x.y + y.y + z.y;
        v.z = x.z + y.z + z.z;
        AddPoint(position, v);
    }
};

static inline float Distance(const CVector3 &displacement, const SClsnConstraint &constraint) {
    float distance = displacement.x * constraint.x;
    distance += displacement.y * constraint.y;
    distance += displacement.z * constraint.z;
    distance += displacement.w * constraint.separation;
    return distance;
}

static inline float Solve(CClsnConstraintsBase::Constraints &constraints, const ConstraintBasis &basis,
                          CVector3 &displacement) {
    SClsnConstraint *first = constraints.begin();
    SClsnConstraint *last = constraints.end();
    dwi::SortAll(first, last, CompareConstraints);
    SClsnConstraint *it;
    for (it = first; it != last; ++it) {
        SClsnConstraint plane(*it);
        float distance = Distance(displacement, plane);
        if (!(distance >= 0.0f)) {
            distance = -distance;
            CVector3 offset;
            offset.Set(plane.x * distance, plane.y * distance, plane.z * distance);
            basis.Apply(offset, displacement);
        }
    }
    float worst = 0.0f;
    for (it = first; it != last; ++it) {
        float remaining = -Distance(displacement, *it);
        if (!(remaining <= worst))
            worst = remaining;
    }
    return worst;
}

int CClsnConstraintsBase::SatisfyConstraints(CMatrix &transform, float x, float y, float z) {
    if (!first.size() && !second.size())
        return 1;

    ConstraintBasis basis;
    basis.right = transform.GetRight();
    basis.front = transform.GetFront();
    basis.up = transform.GetUp();
    basis.rightWeight = x;
    basis.frontWeight = y;
    basis.upWeight = z;
    CVector3 displacement;
    CVector3 &position = displacement;
    ClearPoint(position);
    if (second.size()) {
        for (int i = 0; i < 8; ++i) {
            Solve(first, basis, displacement);
            if (Solve(second, basis, displacement) <= 0.01f)
                break;
        }
    }
    bool satisfied = true;
    if (first.size()) {
        for (int i = 0; i <= 16; ++i) {
            satisfied = Solve(first, basis, displacement) <= 0.01f;
            if (satisfied)
                break;
        }
    }
    transform.Translate(CVector3(displacement));
    return satisfied;
}

// Stand-ins: after SatisfyConstraints .rodata holds 0, 0.01, 1 | 0.01, 1, 0.000001 | 1, 0, 0.00349, 1.00002, which no
// surviving function uses. A function never repeats a constant, so the linker removed at least three. How the values were
// divided among them, and what the functions did, is unknown.
static float RemovedFunction1(float x) { return x > 0.0f ? x + 0.01f : 1.0f; }
static float RemovedFunction2(float x) { return x > 0.01f ? x + 1.0f : 1e-06f; }
static float RemovedFunction3(float x) { return x > 1.0f ? x + 0.0f : x > 0.0034906515f ? x : 1.00002f; }
