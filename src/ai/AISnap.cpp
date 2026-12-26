// AI-assisted reconstruction from GR8E69. See docs/Targeting.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "CAISnap.h"
#include "CAIPhysics.h"
#include "SceneObjects.h"

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

CAISnap::CAISnap() : useAngle(0), active(0) {}

CAISnap::~CAISnap() {}

void CAISnap::Init() {
    useAngle = 0;
    active = 0;
}

void CAISnap::Update(float dt) {
    CVector3 delta, goal;
    if (active) {
        active = 0;
        ((ISceneNode *)soldierObject)->GetPosition(delta);
        goal = position;
        const CVector3 &old = delta;
        goal.z = old.z;
        physics->position = goal;
        Subtract(delta, goal, delta);
        delta *= 1.0f / dt;
        ((CAnimObject *)soldierObject)->velocity = delta;
        if (useAngle) {
            float yaw = ((CAnimObject *)soldierObject)->GetYaw();
            ((CAnimObject *)soldierObject)->SetYaw(angle + yaw);
        }
    }
}

// Stand-in. Proven: the original's constant pool ends with one more 1.0f, and no surviving function uses it, so the linker
// removed one. Its name and body are unknown; most likely an inline member of the class above.
static float RemovedFunction() { return 1.0f; }
