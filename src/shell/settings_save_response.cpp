// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-reset.md.
#include "GameSettingsViews.h"
#include "SaveGameKeyboardPopup.h"

void CGameSettings::PerformSavePointResponse() {
    if (savePointPending) {
        if (savePointSoft) {
            StoreSaveData(true);
        } else {
            if (g_PauseScreen.paused)
                return;
            int saved = g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].saveNamed;
            if (!saved)
                CSaveGameKeyboardPopup::Instance()->CreateName();
            if (g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].saveNamed)
                g_PauseScreen.PushSaveScreen();
        }
        savePointPending = 0;
        savePointSoft = 0;
    }
}
