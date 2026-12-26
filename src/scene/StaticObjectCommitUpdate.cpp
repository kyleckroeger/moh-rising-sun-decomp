// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original static_obj.cpp; member names are descriptive.
#include "SceneObjects.h"
#include "Volume.h"

void CStaticObject::CommitUpdate() {
    IVolume *world = worldVolumeType3;
    if (world != worldVolumeType0)
        world->TransformedCopy(*localVolumeType0, transform);
    if (pathState > 1) {
        CommitPathMotionUpdate();
    } else if (ScriptMoving() || ScriptRotating() || ScriptScaling()) {
        CommitScriptMotionUpdate();
    } else if (flags.motionPlaying) {
        CommitAnimMotionUpdate();
    }
    WeakPtr<CLight, 8> &light = attachedLight;
    if (light) {
        CMatrix matrix;
        CMatrix *saved = &matrix;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        ((ISceneNode *)this)->GetTMLocalToWorld(*saved);
        saved->PreTranslate(attachedLightOffset);
        ((IMovingSceneNode *)light.GetSubject())->SetTMLocalToWorld(*saved);
    }
}
