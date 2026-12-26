// AI-assisted GR8E69 reconstruction. See docs/SceneObjects.md.
#include "PlayerWeaponObject.h"

CPlayerWeaponObject::CPlayerWeaponObject() {
    field_44 = 0;
    field_48 = 0;
    weapon = 0;
    localVolumeType3 = 0;
    localVolumeType0 = 0;
    worldVolumeType3 = 0;
    worldVolumeType0 = 0;
    script = 0;
    collisionId = (EClsnId)-1;
    aimOverlay = 0;
    crosshair = 0;
    muzzleFlash = 0;
    previous = 0;
    next = 0;
}

CPlayerWeaponObject::~CPlayerWeaponObject() {
    FreeAimOverlay();
    FreeCrosshair();
}
