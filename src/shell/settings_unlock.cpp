// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-reset.md.
#include "GameSettingsViews.h"

void CGameSettings::ActivateCheatNamed_Unlock() {
    for (int i = 0; i <= 10; ++i)
        UnlockLevel(i + 1, false);
}
