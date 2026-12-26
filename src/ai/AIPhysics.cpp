// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "CAIPhysics.h"
#include <math.h>

CAIPhysics::CAIPhysics() {
    position.Zero();
    displacement.Zero();
}

CAIPhysics::~CAIPhysics() {}

void CAIPhysics::UpdateOrientationFrom(const CVector3 &a, const CVector3 &b, const CVector3 &c) {
    axes.axis0 = a;
    axes.axis1 = b;
    axes.axis2 = c;
    CalculateDirectionsFromCoord(eulerDirection, axes);
}

static inline void SubtractInto(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

void CAIPhysics::UpdatePositionFrom(const CVector3 &point) {
    SubtractInto(displacement, point, position);
    position = point;
    movementLength = sqrtf(displacement.LengthSquared());
}

// Stand-in. Proven: the original's constant pool has another 1.0f here, and no surviving function uses it, so the
// linker removed one. Returning a vector needs exactly that constant. Guessed: the name and the vector.
CVector3 CAIPhysics::GetPosition() const { return position; }

extern float MathFunAtan2F(float, float);
static inline float ZComponent(const CVector3 &v) { return v.z; }

void CalculateDirectionsFromCoord(CAIFilterRealEulerDirection &direction, CAIFilterRealCoordinateAxes &axes) {
    CVector3 rotated;
    direction.angles.z = MathFunAtan2F(-axes.axis0.y, axes.axis0.x);
    rotated = axes.axis1;
    rotated.RotateAboutZ(-direction.angles.z);
    direction.angles.y = 0.0f;
    direction.angles.x = MathFunAtan2F(-ZComponent(rotated), rotated.y);
}

// Two stand-ins. Proven: the original's constant pool ends with two more 1.0f, and no surviving function uses them. A function
// never repeats a constant, so the linker removed two. Their names and bodies are unknown.
static float RemovedFunction1() { return 1.0f; }
static float RemovedFunction2() { return 1.0f; }
