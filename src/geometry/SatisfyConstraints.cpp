// AI-assisted reconstruction of GR8E69. See docs/research/scene-constraints.md.
#ifdef DECOMP_COMPARE
#include "CollisionConstraints.h"
#include "DwiSceneSort.h"
#include "CMatrix.h"

extern bool CompareConstraints(const SClsnConstraint &, const SClsnConstraint &);

struct ConstraintBasis {
    CVector3 right, front, up;
    float rightWeight, frontWeight, upWeight;

    ConstraintBasis(const CMatrix &matrix, float x, float y, float z) {
        right = matrix.GetRight();
        front = matrix.GetFront();
        up = matrix.GetUp();
        rightWeight = x;
        frontWeight = y;
        upWeight = z;
    }

    static inline float Project(const CVector3 &v, const CVector3 &axis) {
        return v.x * axis.x + v.y * axis.y + v.z * axis.z;
    }

    void Apply(CVector3 &v) const {
        CVector3 x(right), y(front), z(up);
        x *= rightWeight * Project(v, right);
        y *= frontWeight * Project(v, front);
        z *= upWeight * Project(v, up);
        v.x = x.x + y.x + z.x;
        v.y = x.y + y.y + z.y;
        v.z = x.z + y.z + z.z;
    }
};

static inline float Distance(const CVector3 &displacement, const SClsnConstraint &constraint) {
    return displacement.x * constraint.x + displacement.y * constraint.y
         + displacement.z * constraint.z + displacement.w * constraint.separation;
}

static inline float Solve(CClsnConstraintsBase::Constraints &constraints, const ConstraintBasis &basis,
                          CVector3 &displacement) {
    SClsnConstraint *first = constraints.begin();
    SClsnConstraint *last = constraints.end();
    dwi::SortAll(first, last, CompareConstraints);
    for (SClsnConstraint *it = first; it != last; ++it) {
        SClsnConstraint plane(*it);
        float distance = Distance(displacement, plane);
        if (!(distance >= 0.0f)) {
            float scale = -distance;
            CVector3 offset(plane.x * scale, plane.y * scale, plane.z * scale);
            basis.Apply(offset);
            displacement = CVector3(displacement.x + offset.x, displacement.y + offset.y, displacement.z + offset.z);
        }
    }
    float worst = 0.0f;
    for (SClsnConstraint *it = first; it != last; ++it) {
        float remaining = -Distance(displacement, *it);
        if (!(remaining <= worst))
            worst = remaining;
    }
    return worst;
}

int CClsnConstraintsBase::SatisfyConstraints(CMatrix &transform, float x, float y, float z) {
    if (!first.count && !second.count)
        return 1;

    ConstraintBasis basis(transform, x, y, z);
    CVector3 displacement;
    displacement.Zero();
    if (second.count) {
        for (int i = 0; i < 8; ++i) {
            Solve(first, basis, displacement);
            if (Solve(second, basis, displacement) <= 0.01f)
                break;
        }
    }
    bool satisfied = true;
    if (first.count) {
        for (int i = 0; i <= 16; ++i) {
            satisfied = Solve(first, basis, displacement) <= 0.01f;
            if (satisfied)
                break;
        }
    }
    transform.Translate(CVector3(displacement));
    return satisfied;
}

// Separate native recursive instantiation. The top-level pass is inlined above.
namespace dwi {
typedef SClsnConstraint Constraint;
typedef bool (*ConstraintLess)(const Constraint &, const Constraint &);
extern template void sort_<Constraint *, Constraint, ConstraintLess>(Constraint *, Constraint *, ConstraintLess, Constraint *);
}
#endif
