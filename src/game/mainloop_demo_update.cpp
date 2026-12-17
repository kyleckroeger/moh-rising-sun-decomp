// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"
#include "GameSettings.h"
#include "Shell.h"
#include "ShellManager.h"

extern float g_autoPlayDemoMovie;
extern float g_countTickPlayDemoMovie;

void PlayDemoMovie_Reset();

#if defined(DECOMP_COMPARE)
void PlayDemoMovie_Update(float elapsed, CStaticScreen *screen) {
    if (g_inputMgr.GetInputAnyDevice()) {
        PlayDemoMovie_Reset();
        if (screen->intro == LegalIntro)
            screen->intro = LevelIntro;
    } else {
        g_countTickPlayDemoMovie += elapsed;
        if (!(g_countTickPlayDemoMovie < 5400.0f) && screen->intro == LegalIntro) {
            g_autoPlayDemoMovie = 1.0f;
            g_GameFlow.startingMP = 1;
        } else if (!(g_countTickPlayDemoMovie < 1800.0f) && g_GameFlow.levelIsShell) {
            if (g_Shell.engine->checkMovieDemoScreen) {
                g_Shell.PlayMovie(&g_Shell.movies.demo, true);
                g_inputMgr.Update(elapsed);
            }
            PlayDemoMovie_Reset();
        }
    }
}
#endif
