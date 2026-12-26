// AI-assisted reconstruction of source/Character/MatrixBlend.cpp; see docs/Animation.md.
#include "profile.h"
#include "CharacterOperation.h"
#include "EAGLAnim/Skeleton.h"
#include "CharacterBlendMath.h"
#include "CharacterPool.h"

namespace {
static unsigned int size = 16 * sizeof(EALA::Character::MatrixBlend);
// The compiler makes this symbol's file tag at random, so the original one is spelled out.
static EALA::Character::PoolAllocator g_allocator
    __asm__("_49_GLOBAL_.N.source_Character_MatrixBlend.cppMJaaaa.g_allocator") =
        EALA::Character::PoolAllocator("Task Pool (MatrixBlend)", size);
} // namespace

namespace EALA {
namespace Character {

void *MatrixBlend::operator new(unsigned int size) { return g_allocator.Alloc(size); }

void MatrixBlend::operator delete(void *p, unsigned int) { g_allocator.Free(p); }

Resource::Pointer<MatrixBlend> MatrixBlend::Create(Pointer<State> &state, unsigned int substate, Task *parent,
                                                   const char *rowName, const char *columnName,
                                                   MatrixBlendOperator *op, int count, SubTaskInfo *tasks) {
    return new MatrixBlend(state, substate, parent, rowName, columnName, op, count, tasks);
}

MatrixBlend::MatrixBlend(Pointer<State> &state, unsigned int substate, Task *parent, const char *rowName,
                         const char *columnName, MatrixBlendOperator *op, int count, SubTaskInfo *tasks)
    : Task(state, substate, parent), op(op), rowName(rowName), columnName(columnName), count(count) {
    first = second = third = -1;
    for (unsigned int i = 0; i < this->count; ++i)
        this->tasks[i] = tasks[i];
}

MatrixBlend::~MatrixBlend() {}

int MatrixBlend::Busy() {
    if (first < 0)
        return 1;
    return tasks[0].task->Busy();
}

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

void MatrixBlend::PerformBlend(float w0, float w1, float w2, float time, float *pose) {
    EAGLAnim::Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton()->GetAnimSkeleton();
    for (unsigned int i = 0; i < count; ++i) {
        if (i != first && i != second && i != third) {
            tasks[i].task->Evaluate(time, 0);
        }
    }
    float weight = w1 / (w0 + w1);
    PoseBuffer buffer;
    tasks[first].task->Evaluate(time, pose);
    tasks[second].task->Evaluate(time, buffer.pose);
    int i;
    const EAGLAnim::BoneMask *mask = Choreographer::Current()->GetBoneMask();
    for (i = skeleton->GetNumBones() - 1; i >= 0; --i) {
        if (mask && !mask->GetBone(i)) {
            continue;
        }
        int index = i * 12 + 4;
        BlendQuaternion(weight, pose + index, buffer.pose + index, pose + index);
    }
    tasks[third].task->Evaluate(time, buffer.pose);
    for (i = skeleton->GetNumBones() - 1; i >= 0; --i) {
        if (mask && !mask->GetBone(i)) {
            continue;
        }
        int index = i * 12 + 4;
        BlendQuaternion(w2, pose + index, buffer.pose + index, pose + index);
    }
}

void MatrixBlend::Dump(unsigned int depth) {
    DumpPrefix(depth);
    DebugMsg("MatrixBlend\n");
}

} // namespace Character
} // namespace EALA
