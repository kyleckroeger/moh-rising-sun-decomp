// AI-assisted GR8E69 reconstruction. See docs/PlayerObject.md.
#include "CameraShake.h"
#include "SceneObjects.h"
class CStaticObjectFactory {
  public:
    static void DeallocateStaticObject(CStaticObject *);
};
extern void FreeBoxVolume(void *);
extern void FreeAnimatedVolume(void *);
void CAnimatedPlayer::CleanUp() {
    if (localVolume) {
        FreeAnimatedVolume(localVolume);
    }
    if (worldVolume) {
        FreeAnimatedVolume(worldVolume);
    }
    if (localBox) {
        FreeBoxVolume(localBox);
    }
    if (worldBox) {
        FreeBoxVolume(worldBox);
    }
    CSoldierObject *soldier = (CSoldierObject *)this;
    soldier->RemoveWeapons();
    int slot = soldier->GetAttachPoint("head");
    if (slot != -1 && soldier->attachSlots[slot].active && !soldier->attachSlots[slot].keepObject) {
        CStaticObjectFactory::DeallocateStaticObject(soldier->attachSlots[slot].object);
    }
}
