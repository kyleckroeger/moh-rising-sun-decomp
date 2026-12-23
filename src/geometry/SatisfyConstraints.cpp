// AI-assisted reconstruction of GR8E69. See docs/research/scene-constraints.md.
#include "CollisionConstraints.h"
#include "DwiSceneSort.h"
#include "CMatrix.h"

extern bool CompareConstraints(const SClsnConstraint &, const SClsnConstraint &);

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

// Separate native recursive instantiation. The top-level pass is inlined above.
namespace dwi {
typedef SClsnConstraint Constraint;
typedef bool (*ConstraintLess)(const Constraint &, const Constraint &);
extern template void sort_<Constraint *, Constraint, ConstraintLess>(Constraint *, Constraint *, ConstraintLess, Constraint *);
}
