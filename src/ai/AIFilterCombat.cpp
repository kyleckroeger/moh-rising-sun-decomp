// AI-assisted adaptation of CC0 Frontline research, verified against GR8E69.
// See docs/research/frontline-gameplay.md.
#ifdef DECOMP_COMPARE
#include "AIDoodad.h"
#include "SceneObjects.h"
#include "TriggerObject.h"
#include "ScriptRuntime.h"
#include "Weapon.h"

void CAIFilterSoldierObject::SetOneTimeVars() {
    CAISoldierDoodad *doodad = (CAISoldierDoodad *)gameObject;
    CAIObject *ai = object;
    doodad->GetSceneNode();
    bsgo = *(void **)((char *)scriptObject + 0x20);
    BSObject *script = (BSObject *)((ISceneNode *)doodad->soldier)->GetScriptObject();

    unsigned char delay = script->nativeObject->GetInt("ReactionDelay");
    if (delay == 0)
        ai->reactionDelay = 0.1f;
    else
        ai->reactionDelay = (unsigned int)delay * 0.1f;
    switch ((unsigned char)script->nativeObject->GetInt("TrackingDelay")) {
    case 0:
        ai->trackingDelay = 0.2f;
        break;
    case 1:
        ai->trackingDelay = 0.66f;
        break;
    case 2:
        ai->trackingDelay = 0.99f;
        break;
    }

    object->targeting.blindFireMode = script->nativeObject->GetInt("Accuracy");
    switch (object->targeting.blindFireMode) {
    case 0:
        ai->accuracyNear = 3.0f * 0.017453294f;
        ai->accuracyFar = 2.5f;
        break;
    case 1:
        ai->accuracyNear = 2.0f * 0.017453294f;
        ai->accuracyFar = 1.8f;
        break;
    case 2:
        ai->accuracyNear = 0.017453294f;
        ai->accuracyFar = 0.666f;
        break;
    }
    ai->team = script->nativeObject->GetInt("Team");
    ai->unknown599 = 4;
    ai->id = script->nativeObject->GetInt("ID");
    ai->hitPoints = ai->maxHitPoints = script->nativeObject->GetInt("HitPoints");
    ((CAIObjectInterface *)ai)->UpdateFromGameObject((IMovingSceneNode *)doodad->GetSceneNode());
}

void CAIFilterSoldierObject::UpdateManualUpdateVars() {
    CAISoldierDoodad *doodad = (CAISoldierDoodad *)gameObject;
    CAITargeting &targeting = object->targeting;
    CSoldierObject *soldier = doodad->soldier;
    CWeapon *weapon = soldier->weapons[soldier->currentWeaponSlot];
    float speed = 1.0f;
    if (weapon)
        speed = weapon->GetBulletSpeed();
    targeting.inverseBulletSpeed = 1.0f / speed;
    weapon = doodad->soldier->GetCurrentWeapon();
    targeting.weapon = !weapon ? -1 : weapon->weaponClass;
}

// Byte-verified context from AIFilterTank.cpp.
CAIFilterTankObject::CAIFilterTankObject(BSObject *script) : CAIFilterObject(script) {
    char *place = (char *)this + 20;
    if ((unsigned int)place & 15)
        place = (char *)((unsigned int)place & ~15) + 16;
    object = (CAIObject *)new (place) CAITankObject(this);
}

CAIFilterTankObject::~CAIFilterTankObject() {
    if (object)
        delete (CAIObjectInterface *)object;
}

void *CAIFilterTankObject::operator new(unsigned int, void *place) { return place; }

void CAIFilterTankObject::operator delete(void *) {}

void CAIFilterTankObject::SetOneTimeVars() {
    CAITankDoodad *doodad = (CAITankDoodad *)gameObject;
    CAIObject *ai = object;
    scriptObject = (BSObject *)doodad->GetSceneNode()->GetScriptObject();
    bsgo = *(void **)((char *)scriptObject + 0x20);
    BSObject *script = (BSObject *)((ISceneNode *)doodad->tank)->GetScriptObject();

    unsigned char delay = script->nativeObject->GetInt("ReactionDelay");
    if (delay == 0)
        ai->reactionDelay = 0.1f;
    else
        ai->reactionDelay = (unsigned int)delay * 0.1f;
    switch ((unsigned char)script->nativeObject->GetInt("TrackingDelay")) {
    case 0:
        ai->trackingDelay = 0.2f;
        break;
    case 1:
        ai->trackingDelay = 0.66f;
        break;
    case 2:
        ai->trackingDelay = 0.99f;
        break;
    }

    ai->targeting.blindFireMode = script->nativeObject->GetInt("Accuracy");
    switch (ai->targeting.blindFireMode) {
    case 0:
        ai->accuracyNear = 3.0f * 0.017453294f;
        ai->accuracyFar = 2.5f;
        break;
    case 1:
        ai->accuracyNear = 2.0f * 0.017453294f;
        ai->accuracyFar = 1.8f;
        break;
    case 2:
        ai->accuracyNear = 0.017453294f;
        ai->accuracyFar = 0.666f;
        break;
    }
    ai->team = script->nativeObject->GetInt("Team");
    ai->unknown599 = 7;
    ai->id = script->nativeObject->GetInt("ID");
    ai->hitPoints = ai->maxHitPoints = script->nativeObject->GetInt("HitPoints");
    ai->targeting.weapon = 21;
    ((CAIObjectInterface *)ai)->UpdateFromGameObject((IMovingSceneNode *)doodad->GetSceneNode());
}
#endif
