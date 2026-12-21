// AI-assisted GR8E69 reconstruction. The Frontline Soldier_object_ctor.cpp
// by kyleckroeger and contributors (CC0-1.0) informed the construction order.
// See docs/SceneObjects.md.
#include "SoldierConstruction.h"
extern "C" int MUTEX_create(void *);

inline CSoldierObject::Mutex::Mutex() { MUTEX_create(storage); }

CSoldierObject::CSoldierObject()
    : constraints(this), aimClient(this), lookAtClient(this),
      aim(&aimClient), propAim(&aimClient), headTrack(&lookAtClient),
      lipSyncSum(0.0f), lipSyncSamples(0.0f), flagTeam(-1), aiObject(0) {
    lipsyncBlendWeight = 0.0f;
    lipSyncSamples = 0.0f;
    lipSyncSum = 0.0f;
    lipsynchEnabled = 0;
    lipSyncFilter.field4 = 32;
    lipSyncFilter.field8 = 31;
    lipSyncFilter.init = LipSyncFilterInit;
    lipSyncFilter.update = LipSyncFilterUpdate;
    lipSyncFilter.restore = LipSyncFilterRestore;
    lipSyncFilter.owner = this;
}
