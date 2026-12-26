// AI-assisted reconstruction from GR8E69. Part of the original StaticScreen.cpp. Each function draws
// the loading screen twice with clearing off.
#include "CameraShake.h"
#include "Screen.h"
#include "StaticScreen.h"

void CStaticScreen::DrawScreensFull() {
    CSprite sprite(name, (CSprite::ESpriteLoadType)2);
    screen->SetClear(false);
    DrawLoadingScreenFull(sprite);
    DrawLoadingScreenFull(sprite);
}
