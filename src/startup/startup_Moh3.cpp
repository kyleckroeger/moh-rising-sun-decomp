// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
// Sizes are those of the storage symbols. Constructor declarations model
// the ABI at these calls and leave the class layouts opaque.
extern unsigned char g_Shell[15392], g_PauseScreen[136], g_GameSettings[6076];
extern unsigned char g_StaticScreen[92], g_cheats[56], g_screen[960];
extern void *g_hMemoryCard;
extern unsigned int g_GameFlow[5];

extern "C" void constructShell(void *) __asm__("__12ShellManager");
extern "C" void constructPauseMenu(void *) __asm__("__10CPauseMenu");
extern "C" void constructSettings(void *) __asm__("__13CGameSettings");
extern "C" void constructStaticScreen(void *) __asm__("__13CStaticScreen");
extern "C" void resetCheats(void *) __asm__("Reset__15CShippingCheats");
extern "C" void constructScreen(void *, int, int, int)
    __asm__("__11CScreenEAGL12EScreenWidth12EFrameFormat12EDepthFormat");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        constructShell(g_Shell);
        constructPauseMenu(g_PauseScreen);
        constructSettings(g_GameSettings);
        g_hMemoryCard = 0;
        constructStaticScreen(g_StaticScreen);
        resetCheats(g_cheats);
        constructScreen(g_screen, 640, 2, 1);
        g_GameFlow[0] = 0;
        g_GameFlow[1] = 0;
        g_GameFlow[2] = 0;
        g_GameFlow[3] = 0;
        g_GameFlow[4] = 0;
    }
}
