// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AITargeting.h"
#include "AIFilterGlobal.h"
#include "AISplinePath.h"

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void Offset(CAIObject *ai, CVector3 &point, ECollisionTestDirection direction, float distance) {
    switch ((int)direction) {
    case 0:
        point = ai->physics.axes.axis1;
        point *= distance;
        break;
    case 1: {
        const CVector3 &right = ai->physics.axes.axis0;
        Add(point, ai->physics.axes.axis1, right);
        point *= distance * 0.707f;
        break;
    }
    case 2: {
        const CVector3 &right = ai->physics.axes.axis0;
        point = right;
        point *= distance;
        break;
    }
    case 3: {
        const CVector3 &right = ai->physics.axes.axis0;
        Subtract(point, right, ai->physics.axes.axis1);
        point *= distance * 0.707f;
        break;
    }
    case 4:
        point = ai->physics.axes.axis1;
        point *= -distance;
        break;
    case 5: {
        const CVector3 &right = ai->physics.axes.axis0;
        Add(point, ai->physics.axes.axis1, right);
        point *= -distance * 0.707f;
        break;
    }
    case 6: {
        const CVector3 &right = ai->physics.axes.axis0;
        point = right;
        point *= -distance;
        break;
    }
    case 7: {
        const CVector3 &right = ai->physics.axes.axis0;
        Subtract(point, right, ai->physics.axes.axis1);
        point *= -distance * 0.707f;
        break;
    }
    }
}

float CAIObject::PerformCollisionTest(ECollisionTestDirection direction, float distance, ECollisionTestStyle style) {
    CVector3 point;
    Offset(this, point, direction, distance);
    const CVector3 &origin = physics.position;
    point += origin;
    CVector3 &end = point;
    CVector3 start;
    start = origin;
    if (style == 0 || style == 2 || style == 3) {
        end.z += 1.2f;
        start.z += 1.2f;
        distance = CAIFilterGlobal::GetCollisionDistLineToEnvironment(start, end, filter, distance);
        if (distance != -1.0f)
            return distance;
        end.z -= 1.2f;
        start.z -= 1.2f;
    }
    if ((unsigned int)(style - 1) <= 2) {
        end.z += 0.4f;
        start.z += 0.4f;
        distance = CAIFilterGlobal::GetCollisionDistLineToEnvironment(start, end, filter, distance);
        if (distance != -1.0f)
            return distance;
        end.z -= 0.4f;
        start.z -= 0.4f;
    }
    if (style == 3) {
        start = point;
        end.z += -0.4f;
        start.z += 0.4f;
        if (CAIFilterGlobal::GetCollisionDistLineToEnvironment(start, end, filter, -0.8f) == -1.0f)
            return 0.0f;
    }
    return -1.0f;
}

int CAIObject::IsNearbyPositionOnAStarMesh(ECollisionTestDirection direction, float distance) {
    CVector3 point;
    Offset(this, point, direction, distance);
    const CVector3 &origin = physics.position;
    point += origin;
    return AIPathFinding::IsPointOnNetwork(point);
}
