// AI-assisted adaptation of CC0 Frontline research, verified against GR8E69.
// See docs/research/frontline-gameplay.md.
#include "AIDoodad.h"
#include "SceneObjects.h"
#include "TriggerObject.h"
#include "ScriptRuntime.h"
#include "Weapon.h"

// Team, ID and HitPoints also appear in the player filter fragment.
// The first reaction scale precedes the double-aligned conversion constants.
static const struct { char name[16]; } reaction __attribute__((section(".rodata.fields"))) = {"ReactionDelay"};
static const struct { char name[16]; } tracking __attribute__((section(".rodata.fields"))) = {"TrackingDelay"};
static const struct { char name[12]; } accuracy __attribute__((section(".rodata.fields"))) = {"Accuracy"};
static const struct { char name[8]; } fieldTeam __attribute__((section(".rodata.field_team"))) = {"Team"};
static const struct { char name[4]; } fieldID __attribute__((section(".rodata.field_id"))) = {"ID"};
static const struct { char name[12]; } fieldHitPoints __attribute__((section(".rodata.field_hitpoints"))) = {"HitPoints"};
static const struct { float interval; } reactionScale __attribute__((section(".rodata.reaction"))) = {0.1f};

void CAIFilterSoldierObject::SetOneTimeVars() {
    CAISoldierDoodad *doodad = (CAISoldierDoodad *)gameObject;
    CAIObject *ai = object;
    doodad->GetSceneNode();
    bsgo = *(void **)((char *)scriptObject + 0x20);
    BSObject *script = (BSObject *)((ISceneNode *)doodad->soldier)->GetScriptObject();

    unsigned char delay = script->nativeObject->GetInt(reaction.name);
    if (delay == 0)
        ai->reactionDelay = reactionScale.interval;
    else
        ai->reactionDelay = (unsigned int)delay * reactionScale.interval;
    switch ((unsigned char)script->nativeObject->GetInt(tracking.name)) {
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

    ai->SetAccuracy(script->nativeObject->GetInt(accuracy.name));
    ai->team = script->nativeObject->GetInt(fieldTeam.name);
    ai->unknown599 = 4;
    ai->id = script->nativeObject->GetInt(fieldID.name);
    ai->hitPoints = ai->maxHitPoints = script->nativeObject->GetInt(fieldHitPoints.name);
    ((CAIObjectInterface *)ai)->UpdateFromGameObject((IMovingSceneNode *)doodad->GetSceneNode());
}

static inline CWeapon *GetWeapon(const CSoldierObject *soldier) {
    return soldier->weapons[soldier->currentWeaponSlot];
}

static inline float GetBulletSpeed(CWeapon *weapon) {
    float speed = 1.0f;
    if (weapon)
        speed = weapon->GetBulletSpeed();
    return speed;
}

static inline int GetWeaponClass(const CWeapon *weapon) {
    if (!weapon)
        return -1;
    return weapon->GetClass();
}

void CAIFilterSoldierObject::UpdateManualUpdateVars() {
    CAISoldierDoodad *doodad = (CAISoldierDoodad *)gameObject;
    CAITargeting &targeting = object->targeting;
    targeting.inverseBulletSpeed = 1.0f / GetBulletSpeed(GetWeapon(doodad->soldier));
    targeting.weapon = GetWeaponClass(doodad->soldier->GetCurrentWeapon());
}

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

    unsigned char delay = script->nativeObject->GetInt(reaction.name);
    if (delay == 0)
        ai->reactionDelay = 0.1f;
    else
        ai->reactionDelay = (unsigned int)delay * 0.1f;
    switch ((unsigned char)script->nativeObject->GetInt(tracking.name)) {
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

    ai->SetAccuracy(script->nativeObject->GetInt(accuracy.name));
    ai->team = script->nativeObject->GetInt(fieldTeam.name);
    ai->unknown599 = 7;
    ai->id = script->nativeObject->GetInt(fieldID.name);
    ai->hitPoints = ai->maxHitPoints = script->nativeObject->GetInt(fieldHitPoints.name);
    ai->GetTargeting().weapon = 21;
    ((CAIObjectInterface *)ai)->UpdateFromGameObject((IMovingSceneNode *)doodad->GetSceneNode());
}
