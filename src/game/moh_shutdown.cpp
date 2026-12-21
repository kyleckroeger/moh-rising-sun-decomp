// AI-assisted reconstruction from GR8E69 Moh3.cpp. See docs/GameLoop.md.
#include "MohCore.h"

void SoundClose();
void ShutdownREAL();

static void ShutdownCORE() {
    CFont::ShutdownClass();
    CLight::ShutdownClass();
    CProjectileBullet::ShutdownClass();
    CSkyBox::ShutdownClass();
    CSprite::ShutdownClass();
    CCamera::ShutdownClass();
    CDrawContextEAGL::ShutdownClass();
    g_inputMgr.Shutdown();
    SoundClose();
    Game::GetSingleton()->DeInit();
    ShutdownREAL();
    g_screen.Shutdown();
}
