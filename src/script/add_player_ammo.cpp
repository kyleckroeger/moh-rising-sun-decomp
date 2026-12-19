// Codex-assisted adaptation from Frontline src/game/bsbifunc.cpp (CC0).
// See docs/research/frontline-scripts.md for GR8E69 differences.
#include "ScriptBuiltins.h"
#include "SceneNode.h"
#include "CameraShake.h"
#include "Weapon.h"
#include "Objectives.h"

#if defined(DECOMP_COMPARE)
void BIFunc_AddPlayerAmmo(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int crc = *(*stack - (count - 1));
    int amount = *(*stack - (count - 2));
    bool notify = *(bool *)(*stack - (count - 3));
    int message = *(*stack - (count - 4));
    CPlayerObject *player = g_scene.GetPlayer(0);
    CPlayerWeaponObject *object = player->GetWeaponByCRC(crc);
    short slot = player->promptSlot;
    CWeapon *weapon;
    if (object)
        weapon = object->weapon;
    else {
        // This fallback assumes a valid thrown weapon before comparing its CRC.
        weapon = player->thrownWeapon;
        if (weapon->crc != crc)
            weapon = 0;
    }
    if (weapon) {
        weapon->AddAmo(amount);
        if (object) {
            if (!object->IsSelectable() && notify) {
                object->flags |= 0x20000000;
                object->DoneReloading();
                if (message >= 0) {
                    appendMessageToPrompt(g_pPopUpMessageHandler->tables[0].GetString(message), slot);
                    displayPromptBuffer(slot, -1.0f);
                }
            }
            if (!player->GetCurrentWeapon()) {
                object->state = 3;
                ((ISceneNode *)player)->TriggerScriptEvent(164, 0, false);
                player->CycleWeapon(1, 0);
            }
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
#endif
