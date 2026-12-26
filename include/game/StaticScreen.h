// AI-assisted reconstruction from GR8E69 StaticScreen.cpp: the loading screen. Class and method names come from the symbols;
// members are inferred from the methods. See docs/Rendering.md and docs/GameLoop.md.
#ifndef GAME_STATIC_SCREEN_H
#define GAME_STATIC_SCREEN_H
#include "GameSettings.h"
class CScreen;
class CSprite;

// Enum tag from the symbol. Values follow the config keys read by GetIntroMovieInfo.
enum EPlayIntroMovie {
    LevelIntro = 0,
    LegalMovie = 1,
    LegalIntro = 2
};

// The 16-byte block Init allocates; only the word it clears is established.
struct StaticScreenState {
    int unknown00[3];
    int unknown0c; // +0x0c
};

class CStaticScreen {
  public:
    CStaticScreen();
    void Init(CScreen *);
    void StartLoading(int, int, ELanguages, bool);
    void StopLoading();
    void DrawLoadingText();
    void DrawScreensFull();
    void DrawScreens();
    void DrawLoadingScreen(CSprite &);
    void DrawLoadingScreenFull(CSprite &);
    void DrawLoadingProgress(float, char *);

    CScreen *screen;          // +0x00
    CSprite *progressBar;     // +0x04
    CSprite *icon;            // +0x08
    int frame;                // +0x0c; the icon's turn, from 0 to 32.
    char name[64];            // +0x10, the loading screen's sprite name
    StaticScreenState *state; // +0x50
    EPlayIntroMovie intro;    // +0x54
    virtual ~CStaticScreen();
};
extern CStaticScreen g_StaticScreen;
typedef char StaticScreenSizeCheck[sizeof(CStaticScreen) == 92 ? 1 : -1];
#endif
