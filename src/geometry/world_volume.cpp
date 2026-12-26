// AI-assisted reconstruction from GR8E69 world_volume.cpp.
#include "DwiContainers.h"
#include "WorldVolume.h"
#include "CDBObject.h"
#include "CSGVolume.h"

// Construction, destruction and adding or removing sub-volumes, on the dwi list.
CWorldVolume::CWorldVolume(int count) {
    unknown_50 = 0;
    subVolumes.reserve(count);
}

CWorldVolume::~CWorldVolume() {}

void CWorldVolume::AddSubVolume(const CCDBObject &object) {
    subVolumes.push_back(&object);
    UpdateExtents();
}

void CWorldVolume::RemoveSubVolume(const CCDBObject &object) {
    for (dwi::list_iter<const CCDBObject *> i = subVolumes.begin(); i != subVolumes.end(); ++i) {
        if (*i == &object) {
            RemoveSubVolume(i);
            return;
        }
    }
}

void CWorldVolume::RemoveSubVolume(dwi::list_iter<const CCDBObject *> position) {
    subVolumes.erase(position);
    UpdateExtents();
}

// Stand-ins: here .rodata holds two 1.0f that no surviving function uses. A function's constants are never repeated, so the
// linker removed two functions, each probably handling a vector. What they did is unknown.
static CVector3 RemovedFunction1(const CWorldVolume &volume) { return volume.extentLow; }
static CVector3 RemovedFunction2(const CWorldVolume &volume) { return volume.extentHigh; }

// The extents over all sub-volumes.
// The plain references below add no storage; they reproduce the code shape.
static inline float MinOf(float a, float b) {
    if (!(a <= b))
        a = b;
    return a;
}

static inline float MaxOf(float a, float b) {
    if (!(a >= b))
        a = b;
    return a;
}

void CWorldVolume::UpdateExtents() {
    dwi::list<const CCDBObject *> &list = subVolumes;
    if (list.count != 0) {
        CVector3 &initLow = extentLow;
        CVector3 &initHigh = extentHigh;
        initLow.x = 3.4028235e38f;
        initLow.z = 3.4028235e38f;
        initLow.y = 3.4028235e38f;
        initHigh.x = -initLow.x;
        initHigh.y = -initLow.y;
        initHigh.z = -initLow.z;
        dwi::list_iter<const CCDBObject *> i;
        for (i = list.begin(); i != subVolumes.end(); ++i) {
            const CCDBObject *object = *i;
            CVector3 low;
            CVector3 high;
            object->GetExtents(low, high);
            CVector3 &lo = extentLow;
            CVector3 &hi = extentHigh;
            lo.x = MinOf(low.x, lo.x);
            lo.y = MinOf(low.y, lo.y);
            lo.z = MinOf(low.z, lo.z);
            hi.x = MaxOf(high.x, hi.x);
            hi.y = MaxOf(high.y, hi.y);
            hi.z = MaxOf(high.z, hi.z);
        }
    } else {
        extentLow.Zero();
        extentHigh.Zero();
    }
}

// Tests every sub-volume and keeps the nearest line hit, or adds up the contacts.
template <class T>
EClsnState CWorldVolume::TestCollisionWithSubVolumes(const T &other, CCollision &collision,
                                                    bool flag) const {
    EClsnState result = (EClsnState)1;
    for (dwi::list_iter<const CCDBObject *> it = subVolumes.begin(); it != subVolumes.end(); ++it) {
        const CCDBObject *object = *it;
        CCollision candidate(collision);
        candidate.ClearContacts();
        EClsnState state = object->TestCollision(other, candidate, flag);
        if (!collision.contactCount && candidate.lineTest)
            collision.lineTest = candidate.lineTest;
        if (collision.lineTest) {
            // The target skips a greater depth. Unordered values still replace the result.
            if (state != 1 && !(candidate.depth > collision.depth)) {
                collision = candidate;
                result = state;
            }
        } else if (state >= result) {
            result = state;
            collision += candidate;
        }
    }
    return result;
}

// The sub-volume dispatch, extents and the unimplemented tests that return zero.
EClsnState CWorldVolume::TestCollision(const IVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CWorldVolume::TestCollision(const CVolBox &other, CCollision &collision, bool flag) const {
    return TestCollisionWithSubVolumes(other, collision, flag);
}

EClsnState CWorldVolume::TestCollision(const CVolSphere &other, CCollision &collision, bool flag) const {
    return TestCollisionWithSubVolumes(other, collision, flag);
}

EClsnState CWorldVolume::TestCollision(const CVolCapsule &other, CCollision &collision, bool flag) const {
    return TestCollisionWithSubVolumes(other, collision, flag);
}

EClsnState CWorldVolume::TestCollision(const CLine3 &other, CCollision &collision, bool flag) const {
    return TestCollisionWithSubVolumes(other, collision, flag);
}

EClsnState CWorldVolume::TestCollision(const CVolFiber &other, CCollision &collision, bool flag) const {
    return TestCollisionWithSubVolumes(other, collision, flag);
}

EClsnState CWorldVolume::TestCollision(const CAnimatedVolume &other, CCollision &collision, bool flag) const {
    return TestCollisionWithSubVolumes(other, collision, flag);
}

EClsnState CWorldVolume::TestCollision(const CCSGVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

void CWorldVolume::GetExtents(CVector3 &low, CVector3 &high) const {
    low = extentLow;
    high = extentHigh;
}

EClsnState CWorldVolume::TestCollision(const CCDBObject &, CCollision &, bool) const { return (EClsnState)0; }

EClsnState CWorldVolume::TestCollision(const CWorldVolume &, CCollision &, bool) const { return (EClsnState)0; }

EClsnState CWorldVolume::TestCollision(const CVector3 &, CCollision &, bool) const { return (EClsnState)0; }

EClsnState CWorldVolume::TestCollision(const CPlane &, CCollision &, bool) const { return (EClsnState)0; }

EClsnState CWorldVolume::TestCollision(const CTriangle &, CCollision &, bool) const { return (EClsnState)0; }
