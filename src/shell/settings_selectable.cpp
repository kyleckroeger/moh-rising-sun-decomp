// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-reset.md.
#include "GameSettingsViews.h"

void CGameSettings::SetIfCurrentWeaponSelectable(int weaponId, bool selectable, int player) {
    for (int i = 0; i < 8; ++i) {
        if (profile->saveData.ammo[player][i].weaponId == weaponId) {
            profile->saveData.ammo[player][i].selectable = selectable;
            break;
        }
    }
}
