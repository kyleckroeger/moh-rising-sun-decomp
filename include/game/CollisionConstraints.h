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
    CClsnConstraintsBase() {}
    explicit CClsnConstraintsBase(ISceneNode *node) : owner(node) {} // Inferred: a player's owner is stored before the vectors.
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

// The constraints of a player or soldier, with the storage behind the three vectors. The original default construction
// walks the two contact arrays without initializing them. The name is descriptive.
struct ActorConstraints : public CClsnConstraintsBase {
    unsigned char unknown_4c[4];
    SClsnConstraint firstStorage[96], secondStorage[16];
    ActorContact actorStorage[16];
    explicit ActorConstraints(ISceneNode *node) : CClsnConstraintsBase(node) {
        first.UseBuffer(firstStorage, 96);
        second.UseBuffer(secondStorage, 16);
        actors.UseBuffer(actorStorage, 16);
    }
};
typedef char ActorConstraintsSizeCheck[sizeof(ActorConstraints) == 0x7d0 ? 1 : -1];

#endif
