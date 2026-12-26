// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "GameSettings.h"
#include "ScriptRuntime.h"
#include "EAGLTransform.h"

static const char nameProp[] __attribute__((section(".rodata.name_prop"), aligned(4))) = "JO_prop";

// The script payload returned by BSGO_Soldier::GetScriptData, relative to +0x14.
struct SoldierSaveState {
    float hitPoints;
    unsigned char unknown_04[0x28 - 4];
    int value28;
    int hasGag; // Descriptive name for the saved-pose branch at +0x2c.
    int gag;
    int gagType;
    int value38;
    int value3c;
};

class SoldierChoreographerClient {
  public:
    virtual void MoveTo(const COORD3 &, float);
    virtual void *GetSkeleton();
    virtual COORD3 GetPosition();
    virtual float GetRotation();
    virtual void SetPosition(const COORD3 &);
    virtual void SetRotation(const float &);
};

static inline void SaveBehavior(CAIObject *ai, EBehaviorType behavior) {
    // The GR8E69 bool serializer operates on the whole four-byte word.
    int enabled = ai->IsBehaviorEnabled(behavior);
    g_GameSettings.SerializeValue((bool &)enabled);
    if (enabled)
        ai->EnableBehavior(behavior);
    else
        ai->DisableBehavior(behavior);
}

void CSoldierObject::SerializeSaveData() {
    ISceneNode *self = (ISceneNode *)this;
    BSObject *script = (BSObject *)self->GetScriptObject();
    SoldierSaveState *data = (SoldierSaveState *)script->gameObject->GetScriptData();
    g_GameSettings.SerializeValue(data->hitPoints);
    g_GameSettings.SerializeValue(data->value28, 32);
    g_GameSettings.SerializeValue((bool &)canBePushed);
    unsigned int id = ((CAnimObject *)this)->collisionId;
    g_GameSettings.SerializeValue(id, 8);
    ((CAnimObject *)this)->collisionId = (EClsnId)id;
    g_GameSettings.SerializeValue(data->hasGag, 1);
    if (data->hasGag) {
        g_GameSettings.SerializeValue(data->gag, 32);
        g_GameSettings.SerializeValue(data->gagType, 8);
        int value = data->value3c;
        g_GameSettings.SerializeValue(value, 3);
        data->value3c = value;
    }
    // Read the flag again after the script values have been serialized.
    if (data->hasGag) {
        COORD3 position = *(COORD3 *)savedGagState;
        g_GameSettings.SerializeValue(position.x);
        g_GameSettings.SerializeValue(position.y);
        g_GameSettings.SerializeValue(position.z);
        float rotation = savedGagTime;
        g_GameSettings.SerializeValue(rotation);
        *(COORD3 *)savedGagState = position;
        savedGagTime = rotation;
        if (g_GameSettings.SerializingIn()) {
            SoldierChoreographerClient *client = (SoldierChoreographerClient *)((char *)this + 0x38);
            client->SetPosition(position);
            client->SetRotation(rotation);
        }
    } else {
        SoldierChoreographerClient *client = (SoldierChoreographerClient *)((char *)this + 0x38);
        COORD3 position = client->GetPosition();
        g_GameSettings.SerializeValue(position.x);
        g_GameSettings.SerializeValue(position.y);
        g_GameSettings.SerializeValue(position.z);
        float rotation = client->GetRotation();
        g_GameSettings.SerializeValue(rotation);
        client->SetPosition(position);
        client->SetRotation(rotation);
    }
    if (g_GameSettings.SerializingIn())
        data->value38 = 1;

    ISceneNode *weapon = (ISceneNode *)weapons[currentWeaponSlot];
    ISceneNode *prop = GetAttachedObjectAt((char *)nameProp);
    bool hasWeapon = weapon != 0;
    bool hasProp = prop != 0;
    bool drawWeapon = hasWeapon && weapon->IsDrawEnabled();
    bool drawProp = hasProp && prop->IsDrawEnabled();
    g_GameSettings.SerializeValue(hasWeapon);
    g_GameSettings.SerializeValue(hasProp);
    if (hasWeapon)
        g_GameSettings.SerializeValue(drawWeapon);
    if (hasProp)
        g_GameSettings.SerializeValue(drawProp);
    if (g_GameSettings.SerializingIn()) {
        if (weapon)
            weapon->SetDrawEnabled(drawWeapon);
        if (prop)
            prop->SetDrawEnabled(drawProp);
    }

    CAIObject *ai = self->GetAIObject();
    SaveBehavior(ai, (EBehaviorType)1);
    SaveBehavior(ai, (EBehaviorType)2);
    SaveBehavior(ai, (EBehaviorType)3);
    SaveBehavior(ai, (EBehaviorType)4);
    SaveBehavior(ai, (EBehaviorType)5);
    SaveBehavior(ai, (EBehaviorType)6);
    SaveBehavior(ai, (EBehaviorType)7);
    SaveBehavior(ai, (EBehaviorType)8);
    SaveBehavior(ai, (EBehaviorType)9);
    SaveBehavior(ai, (EBehaviorType)10);
    int team = ai->team;
    g_GameSettings.SerializeValue(team, 3);
    if (g_GameSettings.SerializingIn()) {
        ai->team = team;
        if (((BSObject *)self->GetScriptObject())->nativeObject->GetInt("Team") != ai->team)
            self->TriggerScriptEvent(377, (void *)ai->team, false);
    }
}
