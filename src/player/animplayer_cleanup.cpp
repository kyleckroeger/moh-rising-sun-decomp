// AI-assisted GR8E69 reconstruction. See docs/PlayerObject.md.
#include "CameraShake.h"
#include "SceneObjects.h"
#include "StaticObjectFactory.h"
extern void FreeBoxVolume(void *);
extern void FreeAnimatedVolume(void *);
void CAnimatedPlayer::CleanUp() {
    if (localVolumeType0) {
        FreeAnimatedVolume(localVolumeType0);
    }
    if (worldVolumeType0) {
        FreeAnimatedVolume(worldVolumeType0);
    }
    if (localVolumeType3) {
        FreeBoxVolume(localVolumeType3);
    }
    if (worldVolumeType3) {
        FreeBoxVolume(worldVolumeType3);
    }
    RemoveWeapons();
    int slot = GetAttachPoint("head");
    if (slot != -1 && attachSlots[slot].active && !attachSlots[slot].keepObject) {
        CStaticObjectFactory::DeallocateStaticObject(attachSlots[slot].object);
    }
}
