// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SoldierConstruction.h"
extern "C" int MUTEX_destroy(void *);

CSoldierObject::~CSoldierObject() {
    MUTEX_destroy(lipsyncMutex.storage);
    if (localVolumeType0) delete localVolumeType0;
    if (worldVolumeType0) delete worldVolumeType0;
}
