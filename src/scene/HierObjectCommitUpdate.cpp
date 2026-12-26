// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original hierobject.cpp; member names are descriptive.
#include "SceneObjects.h"
#include "Volume.h"

void CHierObject::CommitUpdate() {
    IVolume *world = worldVolumeType3;
    if (world != worldVolumeType0)
        world->TransformedCopy(*localVolumeType0, transform);
    if (pathState > 1) {
        CommitPathMotionUpdate();
        attachOffset = transform.GetPos();
        orientation.SetFromMatrix(transform);
    } else if (ScriptMoving() || ScriptRotating() || ScriptScaling()) {
        CommitScriptMotionUpdate();
    } else if (flags.motionPlaying) {
        CommitAnimMotionUpdate();
    }
    for (CHierObject *child = firstChild; child; child = child->nextSibling)
        ((ISceneNode *)child)->CommitUpdate();
    hierFlags.collided = 0;
}
