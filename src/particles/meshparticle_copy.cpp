// AI-assisted GR8E69 reconstruction. See docs/research/animation-render-tails.md.
#include "profile.h"
#include "MeshParticle.h"

MeshParticle::MeshParticle(const MeshParticle &other)
    : position(other.position), velocity(other.velocity), color(other.color),
      colorRate(other.colorRate), angles(other.angles), angularVelocity(other.angularVelocity),
      life(other.life), lifeRate(other.lifeRate), scale(other.scale), scaleRate(other.scaleRate) {}
