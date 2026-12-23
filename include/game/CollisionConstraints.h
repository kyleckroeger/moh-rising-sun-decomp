// AI-assisted reconstruction of GR8E69. See docs/research/scene-constraints.md.
#ifndef GAME_COLLISION_CONSTRAINTS_H
#define GAME_COLLISION_CONSTRAINTS_H
#include "DwiContainers.h"
#include "CVector3.h"

class CCollision;
class CMatrix;
class ISceneNode;

// The fourth word is separation, unlike the fourth word of CVector3.
struct SClsnConstraint {
    float x, y, z, separation;
    SClsnConstraint() {}
    SClsnConstraint(const CVector3 &normal, float d)
        : x(normal.x), y(normal.y), z(normal.z), separation(d) {}
    SClsnConstraint(const SClsnConstraint &other)
        : x(other.x), y(other.y), z(other.z), separation(other.separation) {}
    SClsnConstraint operator=(const SClsnConstraint &other) {
        x = other.x;
        y = other.y;
        z = other.z;
        separation = other.separation;
        return *this;
    }
};

class CClsnConstraintsBase {
  public:
    typedef dwi::fast_vec<SClsnConstraint> Constraints;
    bool AddConstraints(const CCollision &, bool);
    static bool AddConstraints(Constraints &, const CCollision &, bool);
    int SatisfyConstraints(CMatrix &, float, float, float);
    ISceneNode *owner;
    Constraints first, second;
    struct ActorContact {
        ISceneNode *actor;
        int type;
    };
    dwi::fast_vec<ActorContact> actors; // +0x34, parallel to the second group.

};

#endif
