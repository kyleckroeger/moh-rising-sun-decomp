// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#ifndef GAME_AIM_MODIFIER_H
#define GAME_AIM_MODIFIER_H
#pragma interface
#include "ResourceTypes.h"
#include "EAGLAnim/Skeleton.h"
#include "DwiContainers.h"

namespace EALA {
namespace Character {
class AimModifier : public Choreographer::PoseModifier {
  public:
    class Client; // AimModifierClient.h
    explicit AimModifier(Client *);
    virtual ~AimModifier();
    virtual void ModifyPose(float, float *);
    void SetEnabled(bool);
    void Init(const EAGLAnim::Skeleton *, float, float, int, int, int);
    struct Joint {
        int index;
        COORD4 rotation;
    };
    int enabled, reset, active;
    int firstJoint, lastJoint, targetJoint;
    float speed, weight, limit, halfCos, halfSin;
    float damping;
    Client *client;
    Joint jointStorage[8];
    int pathStorage[24];
    dwi::fast_vec<Joint> joints;
    dwi::fast_vec<int> path;
};
} // namespace Character
} // namespace EALA
#endif
