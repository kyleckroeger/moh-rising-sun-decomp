// Codex-assisted adaptation from Frontline src/game/anim_obj.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "SceneObjects.h"
#include "Fiber.h"

void CAnimObject::DetectGround() {
    hurtlingBlocked = 0;
    if (groundCheck && gravity && !onGround) {
        CCollision collision;
        ISceneNode *world = (ISceneNode *)g_scene.world;
        IVolume *volume = (IVolume *)world->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CVector3 pos = transform.GetPos();
        CLine3 line(CVector3(pos.x, pos.y, pos.z + 100.0f),
                    CVector3(pos.x, pos.y, pos.z - 100.0f));
        CVolFiber fiber(line);
        if (volume->TestCollision(fiber, collision, true) == 1)
            hurtlingBlocked = 1;
    }
    if (hurtlingBlocked) {
        CVector3 &v = velocity;
        v.z = v.y = v.x = 0.0f;
    }
}
