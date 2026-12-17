// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"
#include "LevelAllocationScope.h"
#include "LoopScreen.h"
#include "WorldObject.h"

extern CDrawContext *g_pDrawContext;
extern CCamera g_camera;
extern CViewport g_viewport;
extern int g_logicalFrameNum;
void StartupSubtitles();
class BSObject;
class TriggerObject;
int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);
extern "C" void *DWI_alloc(const char *, int, int);
inline void *operator new(unsigned int, void *p) { return p; }

void Gameloop_LoadLevel(CStaticScreen *screen) {
    LevelAllocationScope scope("Gameloop_LoadLevel");
    if (!g_pDrawContext)
        g_pDrawContext = g_screen.NewDrawContext(g_camera, g_viewport);
    StartupSubtitles();
    Gameloop_SetupControllers();
    g_pWorld = new (DWI_alloc("source/game_logic/mainloop.cpp:1281", 352, 1024)) CWorldObject;
    g_GameLoop.fixup = 0;
    g_GameLoop.state = 0;
    Gameloop_LoadLevelPlayIntroMovie(screen);
    BSSendMessage(357, 0, 0, 0, 0);
    g_logicalFrameNum = 0;
}
