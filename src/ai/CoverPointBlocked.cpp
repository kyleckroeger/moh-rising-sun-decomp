// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBehavior.h"
#include "TriggerObject.h"
#include "SceneNode.h"

extern "C" float sqrtf(float);

int CCoverPoint::IsBlocked(const CVector3 &point) {
    CPlayerObject *player = g_scene.GetPlayer(0);
    CVector3 position;
    if (player) {
        ((ISceneNode *)player)->GetPosition(position);
        position -= point;
        if (sqrtf(position.LengthSquared()) < 3.0f)
            return 1;
    }
    return 0;
}
