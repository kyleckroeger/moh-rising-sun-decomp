// AI-assisted reconstruction from GR8E69. See docs/research/bot-weapons.md.
#include "AIBot.h"
#include "ObjCreate.h"
#include "Weapon.h"
#include "ScriptTimers.h"

DumpObject *HitDumpObject(CStaticObject *, PickupInfo *);

void CBotObject::HitPickup(CStaticObject *object) {
    int take = 0;
    PickupInfo pickup;
    DumpObject *item = HitDumpObject(object, &pickup);
    if (!item)
        return;
    if (pickup.value20 == 2 || pickup.value20 == 3) {
        take = 1;
        CWeapon *weapon = 0;
        for (unsigned int i = 0; i < 4; ++i) {
            CWeapon *candidate = ((CSoldierObject *)this)->GetWeapon(i);
            if (candidate->crc == pickup.value04)
                weapon = candidate;
        }
        if (weapon) {
            AddAmmo(weapon, pickup.value00);
            if (pickup.value20 == 3) {
                for (int i = 0; i < 4; ++i) {
                    if (((CSoldierObject *)this)->GetWeapon(i) == weapon) {
                        weapons[i].weapon = 1;
                        wantWeapon = 0;
                        break;
                    }
                }
            }
        }
    } else if (pickup.value20 == 1)
        take = AddHealth(pickup.value00);
    if (take) {
        if (pickup.script)
            BSObjectTriggerEvent(pickup.script, 116, 0, 0, true);
        MarkDumpObjectForDestruction(item);
    }
}
