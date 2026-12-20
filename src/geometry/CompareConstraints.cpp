// AI-assisted reconstruction of GR8E69. See docs/research/scene-constraints.md.
#include "CollisionConstraints.h"

static bool CompareConstraints(const SClsnConstraint &a, const SClsnConstraint &b) {
    return a.separation < b.separation;
}
