// AI-assisted reconstruction from GR8E69 with CC0 Frontline research.
// See docs/research/frontline-gameplay.md.
#include "CameraShake.h"
#include "BSGameObject.h"
#include "ScriptRuntime.h"
#include "ScriptTimers.h"
#include "TriggerObject.h"
#include "Volume.h"

// The script event's record; the layout is shared with the player's hit event.
struct BS_STRUCT_HitByBulletInfo_struct {
    BSObject *source;
    float damage;
    int direction;
    int bulletType;
    int location;
    unsigned char unknown_14[4];
    float offsetX; // +0x18; hit position relative to the object.
    float offsetY; // +0x1c
};

void CStaticObject::AttemptCollisionDamage(const CCollision &collision) {
    if (!flags.allowCollisionDamage || (pathMaxSpeed == 0.0f && pathSpeed == 0.0f && dumpAge == 0.0f))
        return;
    ISceneNode *other = (ISceneNode *)(collision.first == this ? collision.second : collision.first);
    BS_STRUCT_HitByBulletInfo_struct hit;
    hit.source = script;
    hit.damage = 1.0f;
    hit.location = 9;
    hit.direction = 1;
    hit.bulletType = 5;
    if (((CStaticObjectInterface *)this)->AsHierTankObject()) {
        hit.damage = 0.0f;
        if (other->GetScriptObject() && ((BSObject *)other->GetScriptObject())->nativeObject) {
            int team = ((BSObject *)other->GetScriptObject())->nativeObject->GetInt("Team");
            CAIObject *ai = ((ISceneNode *)this)->GetAIObject();
            if (ai && ai->IsValidTargetTeam(team)) {
                if (other->AsPlayerObject())
                    hit.damage = other->AsPlayerObject()->GetHitpoints();
                else
                    hit.damage = 1.0f;
            }
        }
    } else if (other->AsPlayerObject()) {
        if (other->AsPlayerObject()->IsInvincible()) {
            hit.damage = 0.0f;
        } else {
            BSObject *target = (BSObject *)other->GetScriptObject();
            if (target && target->gameObject && target->gameObject->GetScriptData())
                hit.damage = *(float *)script->gameObject->GetScriptData();
        }
    }
    if (other->GetScriptObject())
        BSObjectTriggerEvent((BSObject *)other->GetScriptObject(), 193, &hit, 0, true);
}
