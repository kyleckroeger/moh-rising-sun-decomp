// AI-assisted reconstruction from GR8E69. See docs/research/bot-weapons.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "Weapon.h"
#include "StringCRC.h"

// The two original functions cache their CRC and guard independently.
// These declarations bind to the four file-local BSS symbols in bsbifunc.cpp.
extern unsigned int grenadeCRC asm("CRCtype.12272");
extern int grenadeGuard asm("_.tmp_2.12273");
extern unsigned int soldierGrenadeCRC asm("CRCtype.12277");
extern int soldierGrenadeGuard asm("_.tmp_3.12278");

static inline void GiveGrenade(CSoldierObject *soldier, unsigned int crc) {
    soldier->AddWeapon(3, crc, 999);
    if (soldier->weapons[soldier->currentWeaponSlot]->properties->field_62 == 0)
        soldier->SetCurrentWeapon(3, 0, false);
    else
        soldier->SetCurrentWeapon(3, 1, false);
}

void BIFunc_GiveEnemyGrenadeWeapon(int **stack, void *object) {
    if (!grenadeGuard) {
        grenadeCRC = GetStringCRC("Grenade");
        grenadeGuard = 1;
    }
    GiveGrenade((CSoldierObject *)object, grenadeCRC);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_GiveEnemyGrenadeWeapon(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)args[2];
    CSoldierObject *soldier = 0;
    if (target && target->gameObject && target->gameObject->GetSceneNode())
        soldier = (CSoldierObject *)target->gameObject->GetSceneNode();
    else
        // The original adjusts the stack here and still falls through.
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    if (!soldierGrenadeGuard) {
        soldierGrenadeCRC = GetStringCRC("Grenade");
        soldierGrenadeGuard = 1;
    }
    GiveGrenade(soldier, soldierGrenadeCRC);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
