// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"
#include "GameSettingsViews.h"
#include "Shell.h"

// First player data starts eight bytes into multiplayer setup.
// Narrow view of the controller byte in the 20-byte slots.
struct ControllerSlot {
    unsigned char unknown_00[15];
    signed char port;
    unsigned char view; // +0x10, used in Phase07.
    unsigned char unknown_11[3];
};

extern KEYMAP g_config_keymap[4][64];

void Gameloop_SetupControllers() {
    if (g_bInMultiplayerMode) {
        for (int i = 0; i < g_NumPlayers; ++i) {
            int offset = 8 + i * sizeof(ControllerSlot);
            g_inputMgr.SetController(i, ((ControllerSlot *)((char *)MPSetup() + offset))->port);
            g_inputMgr.SetKeymap(i, g_config_keymap[i]);
            g_GameSettings.InitControllerFromOptions(i);
        }
    } else if (g_bCoopMultiplayer) {
        for (int i = 0; i < 2; ++i) {
            unsigned char profile = g_GameSettings.profile->profileIndex[(unsigned char)i];
            g_inputMgr.SetController(i, ((ControllerSlot *)((char *)MPSetup() + 8))[profile].port);
            g_inputMgr.SetKeymap(i, g_config_keymap[i]);
            g_GameSettings.InitControllerFromOptions(i);
        }
    }
}
