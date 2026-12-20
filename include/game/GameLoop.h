// AI-assisted GR8E69 reconstruction. Scoped loading views, see docs/GameLoop.md.
#ifndef GAME_GAME_LOOP_H
#define GAME_GAME_LOOP_H
#include "GameSettings.h"
#include "GameSettings.h"

// Enum tag from the symbol. Values follow the config keys read by GetIntroMovieInfo.
enum EPlayIntroMovie {
    LevelIntro = 0,
    LegalMovie = 1,
    LegalIntro = 2
};

class CStaticScreen {
  public:
    void StartLoading(int, int, ELanguages, bool);
    void StopLoading();
    void DrawLoadingText();
    void DrawScreensFull();
    void DrawScreens();
    void DrawLoadingProgress(float, char *);
    unsigned char unknown00[0x54];
    EPlayIntroMovie intro;
};

class ThreadJob;
class CMoviePlayer;
class CWorldObject;
extern CWorldObject *g_pWorld;

// g_GameLoop is a separate 20-byte object from g_GameFlow and g_LoopState.
struct GameLoopView {
    int fixup;
    int unknown04;
    float progress;
    char *label;
    int state;
};
extern GameLoopView g_GameLoop;
struct FixupCallback {
    int background;
    void (*run)();
};
extern FixupCallback g_FixupCallbacks[11];

void LoadLevelPlayMovie_ForegroundThread();

void Gameloop_Progress(float, char *);
void Gameloop_AcquireCompartments(bool);
void Gameloop_LoadLevelPlayIntroMovie(CStaticScreen *);
void Gameloop_SetupControllers();
void Gameloop_WaitLoadLevelStart(CStaticScreen *);
void Gameloop_WaitLoadLevelDone(CStaticScreen *, bool, void *, int);
void Gameloop_GetIntroMovieInfo(EPlayIntroMovie, char *, char *, char *);
void LoadLevelPlayMovie_BackgroundThread(ThreadJob &);
bool MovieCallBack(CMoviePlayer *);
bool LoadLevelPlayMovie_ForegroundThread_MovieCallBack(CMoviePlayer *);
#endif
