// Scoped view of StaticScreen.cpp. See docs/Rendering.md.
#ifndef GAME_LOADING_SCREEN_DRAWING_H
#define GAME_LOADING_SCREEN_DRAWING_H
#include "SpriteDraw.h"
#include "DrawContext.h"

class CStaticScreen {
  public:
    void DrawLoadingScreen(CSprite &);
    void DrawLoadingScreenFull(CSprite &);
    void DrawLoadingProgress(float, char *);

    CScreen *screen;
    CSprite *progressBar;
    CSprite *icon;
    int frame; // +0x0c
};
void WaitScreen();

#endif
