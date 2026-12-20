// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
#include "CameraShake.h"
#include "ScriptRuntime.h"
#include "TriggerObject.h"
#include "Objectives.h"
#include "ObjCreate.h"

static const float minimumHealth[] __attribute__((section(".rodata.zero"))) = {0.0f};
DumpObject *HitDumpObject(CStaticObject *, PickupInfo *);
int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);
int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);
// The file-local helper is built separately from this fragment of player.cpp.
void PlaySoundAlias(ISceneNode *, unsigned int);

static inline void Prompt(CPlayerObject *player, int message) {
    if (message > 0) {
        appendMessageToPrompt(g_pPopUpMessageHandler->tables[0].GetString(message), player->viewWord);
        displayPromptBuffer(player->promptSlot, -1.0f);
    }
}

static inline void NotifyPickup(PickupInfo &pickup) {
    if (pickup.script)
        BSObjectTriggerEvent(pickup.script, 116, 0, 0, true);
}

void CPlayerObject::HitPickup(CStaticObject *object) {
    PickupInfo pickup;
    DumpObject *dump = HitDumpObject(object, &pickup);
    if (!dump)
        return;

    CPlayerWeaponObject *slot = GetWeaponByCRC(pickup.value04);
    if (slot) {
        bool acquired = false;
        CWeapon *weapon = slot->weapon;
        if (!slot->IsSelectable() && pickup.value20 == 3) {
            acquired = true;
            slot->enabled = acquired;
            if (!currentWeapon)
                CycleWeapon(1, 0);
        }
        int maximum = weapon->properties->infoValue1;
        int reserve = weapon->reserveAmmo;
        bool added = false;
        if (pickup.value00 > 0 && reserve < maximum) {
            slot->AddAmo(pickup.value00);
            if (acquired) {
                slot->DoneReloading();
                Prompt(this, pickup.value08);
            } else {
                Prompt(this, pickup.value0c);
            }
            added = true;
        }
        if (added) {
            NotifyPickup(pickup);
            ((ISceneNode *)this)->TriggerScriptEvent(164, 0, false);
            PlaySoundAlias((ISceneNode *)this, pickup.value18);
            MarkDumpObjectForDestruction(dump);
        }
    } else if (thrownWeapon && thrownWeapon->crc == pickup.value04) {
        CWeapon *weapon = thrownWeapon;
        int count = GetNumGrenades();
        int maximum = weapon->properties->infoValue1;
        bool added = false;
        if (pickup.value00 > 0 && count < maximum) {
            Prompt(this, pickup.value0c);
            weapon->AddAmo((short)pickup.value00);
            NotifyPickup(pickup);
            added = true;
        }
        if (added) {
            PlaySoundAlias((ISceneNode *)this, pickup.value18);
            MarkDumpObjectForDestruction(dump);
        }
    } else if (pickup.value10) {
        PlaySoundAlias((ISceneNode *)this, pickup.value18);
        Prompt(this, pickup.value08);
        BSSendMessage(379, pickup.script, 0, 0, this);
        NotifyPickup(pickup);
        MarkDumpObjectForDestruction(dump);
    } else {
        BSObject *owner = (BSObject *)((ISceneNode *)this)->GetScriptObject();
        if (!owner)
            return;
        float *health = (float *)owner->gameObject->GetScriptData();
        if (!owner->nativeObject || !health)
            return;
        float maximum = (float)owner->nativeObject->GetInt("HitPoints");
        bool healed = false;
        float next = *health + (float)pickup.value00;
        if (*health != maximum) {
            if (!(next <= maximum)) next = maximum;
            if (!(next >= minimumHealth[0])) next = minimumHealth[0];
            *health = next;
            healed = true;
            PlaySoundAlias((ISceneNode *)this, pickup.value18);
            Prompt(this, pickup.value08);
        }
        if (healed) {
            NotifyPickup(pickup);
            MarkDumpObjectForDestruction(dump);
        }
    }
}
