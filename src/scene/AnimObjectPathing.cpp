// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"

extern "C" float atan2f(float, float);

static inline float PathTurn(float turn, const float &time) {
    float low = -3.14159274f, high = 3.14159274f;
    if (!(turn <= high)) {
        do {
            turn -= 6.28318548f;
        } while (turn > high);
    }
    if (!(turn >= low)) {
        do {
            turn += 6.28318548f;
        } while (turn < low);
    }
    if (turn > time * 6.28318548f)
        turn = time * 6.28318548f;
    else if (!(turn >= time * -6.28318548f))
        turn = time * -6.28318548f;
    return turn;
}

void CAnimObject::Pathing_cb(const float &time) {
    if (moveTargetPending && !animTurned) {
        moveTarget -= transform.GetPos();
        yawRate = PathTurn(atan2f(-moveTarget.x, moveTarget.y) - yaw, time);
    }
    moveTargetPending = 0;
}

void CAnimObject::PathingFacing_cb(const float &time) {
    if (moveTargetPending && !animTurned) {
        moveTarget -= transform.GetPos();
        float heading = atan2f(-moveTarget.x, moveTarget.y);
        float facing = 0.0f;
        if (locomotionType == 0)
            facing = yaw;
        else if (locomotionType == 1)
            facing = yaw - 3.14159274f;
        else if (locomotionType == 2)
            facing = yaw + 1.57079637f;
        else if (locomotionType == 3)
            facing = yaw - 1.57079637f;
        yawRate = PathTurn(heading - facing, time);
    }
    moveTargetPending = 0;
}
