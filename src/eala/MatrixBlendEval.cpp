// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "profile.h"
#include "CharacterOperation.h"
#include "EAGLAnim/Skeleton.h"

namespace EALA {
namespace Character {

static inline void Cross(COORD3 &out, const COORD3 &a, const COORD3 &b) {
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
}

void MatrixBlend::EvalPose(float time, float *pose) {
    if (!pose) {
        return;
    }
    COORD3 point;
    {
        COORD3 v = {};
        v.x = Choreographer::Current()->GetClient()->GetValue(rowName);
        v.y = Choreographer::Current()->GetClient()->GetValue(columnName);
        point = v;
    }
    for (unsigned int i = 0; i < (unsigned int)op->weightCount; ++i) {
        // Each entry names the three tasks at a triangle's vertices.
        int ia = op->weights[i].a;
        int ib = op->weights[i].b;
        int ic = op->weights[i].c;
        COORD3 a;
        {
            COORD3 v = {};
            v.x = tasks[ia].x;
            v.y = tasks[ia].y;
            a = v;
        }
        COORD3 b;
        {
            COORD3 v = {};
            v.x = tasks[ib].x;
            v.y = tasks[ib].y;
            b = v;
        }
        COORD3 c;
        {
            COORD3 v = {};
            v.x = tasks[ic].x;
            v.y = tasks[ic].y;
            c = v;
        }

        // For each vertex form a vector to the query and one to the next vertex.
        // These are planar vectors with zero z, copied from separate temporaries.
        COORD3 ap;
        {
            COORD3 v = {};
            v.x = point.x - a.x;
            v.y = point.y - a.y;
            ap = v;
        }
        COORD3 ab;
        {
            COORD3 v = {};
            v.x = b.x - a.x;
            v.y = b.y - a.y;
            ab = v;
        }
        COORD3 bp;
        {
            COORD3 v = {};
            v.x = point.x - b.x;
            v.y = point.y - b.y;
            bp = v;
        }
        COORD3 bc;
        {
            COORD3 v = {};
            v.x = c.x - b.x;
            v.y = c.y - b.y;
            bc = v;
        }
        COORD3 cp;
        {
            COORD3 v = {};
            v.x = point.x - c.x;
            v.y = point.y - c.y;
            cp = v;
        }
        COORD3 ca;
        {
            COORD3 v = {};
            v.x = a.x - c.x;
            v.y = a.y - c.y;
            ca = v;
        }

        // The point is inside if all three oriented edge tests agree.
        COORD3 sideA, sideB, sideC;
        Cross(sideA, ap, ab);
        Cross(sideB, bp, bc);
        Cross(sideC, cp, ca);
        int inside = 0;
        if ((sideA.z >= 0.0f && sideB.z >= 0.0f && sideC.z >= 0.0f) ||
            (sideA.z < 0.0f && sideB.z < 0.0f && sideC.z < 0.0f)) {
            inside = 1;
        }

        if (inside) {
            first = ia;
            second = ib;
            third = ic;
            // The first two subtriangle area ratios determine the final weight.
            COORD3 area, areaA, areaB;
            Cross(area, ab, bc);
            Cross(areaA, bc, cp);
            Cross(areaB, ca, ap);
            float wa = areaA.z / area.z;
            if (wa < 0.0f) {
                wa = -wa;
            }
            float wb = areaB.z / area.z;
            if (wb < 0.0f) {
                wb = -wb;
            }
            PerformBlend(wa, wb, 1.0f - wa - wb, time, pose);
            return;
        }
    }

    EAGLAnim::Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton()->GetAnimSkeleton();
    skeleton->GetStillPose(pose, Choreographer::Current()->GetBoneMask());
    DebugMsg("MATRIX BLEND: Did not find a valid region! ");
    DebugMsg("(coords: %.4f, %.4f. Locking still pose!)\n", point.x, point.y);
}

} // namespace Character
} // namespace EALA
