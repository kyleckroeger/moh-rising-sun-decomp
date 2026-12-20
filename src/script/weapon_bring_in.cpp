// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "SoundEventInit.h"
#include "CameraShake.h"
#include "Weapon.h"

inline ChangeWeaponSoundEvent::ChangeWeaponSoundEvent() : field_3c(1) {}

void BIFunc_PlayWeaponBringInSound(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CPlayerWeaponObject *source = (CPlayerWeaponObject *)*(*stack - (count - 1));
    CWeapon *weapon = source->weapon;
    ChangeWeaponSoundEvent storage;
    ChangeWeaponSoundEvent &event = storage;
    event.field_3c = weapon->GetWeaponSoundType();
    int result = event.ChangeWeaponSoundEvent::SendEvent();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}
