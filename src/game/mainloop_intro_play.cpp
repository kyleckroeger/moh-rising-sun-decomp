// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"
#include "MovieLoad.h"
#include "WorldObject.h"
#include "GameSettings.h"
#include <string.h>

class Thread {
  public:
    int Add(void (*)(ThreadJob &), void *, int, void (*)(ThreadJob &), void (*)(ThreadJob &));
};

class Game {
  public:
    static Game *GetSingleton();
    virtual ~Game();
    virtual void Init() = 0;
    virtual void DeInit() = 0;
    virtual Thread *GetBackgroundThread() = 0;
};

bool TLT_FileExists(const char *);

#if defined(DECOMP_COMPARE)
void Gameloop_LoadLevelPlayIntroMovie(CStaticScreen *screen) {
    Game::GetSingleton()->GetBackgroundThread()->Add(LoadLevelPlayMovie_BackgroundThread, 0, -3, 0, 0);
    if (g_GameSettings.GetCurrentSavePointID()) {
        Gameloop_WaitLoadLevelDone(screen, true, 0, 0);
        return;
    }
    EPlayIntroMovie intro = screen->intro;
    char movie[64], text[64], time[64];
    Gameloop_GetIntroMovieInfo(intro, movie, text, time);
    char *extension = strrchr(movie, '.');
    if (extension)
        strcpy(extension, ".MAD");
    if (!TLT_FileExists(movie)) {
        Gameloop_WaitLoadLevelDone(screen, false, 0, 0);
        return;
    }
    CMoviePlayer player;
    bool duringLoad = false;
    switch (intro) {
    case LevelIntro:
        duringLoad = g_GameSettings.movies.movieLoad;
        break;
    // Both legal cases disable skipping. Separate arms preserve the switch layout.
    case LegalMovie:
        player.allowSkip = false;
        duringLoad = true;
        break;
    case LegalIntro:
        player.allowSkip = false;
        duringLoad = true;
        break;
    }
    if (duringLoad)
        Gameloop_WaitLoadLevelStart(screen);
    SCoreGameSettings *settings = g_GameSettings.profile;
    if (settings->profiles[settings->profileIndex[0]].languageSelected)
        player.SetupSubtitle(false, text, g_GameSettings.movies.movieFont,
                             g_GameSettings.movies.movieBack, time, settings->language);
    int size = g_GameSettings.movies.movieMemory;
    void *heap = 0;
    // Borrow can change size. Keep the original zero test for Return.
    bool noHeap = size == 0;
    if (!noHeap)
        heap = g_pWorld->Borrow(size);
    if (duringLoad)
        player.PlayMovie(heap, size, movie, LoadLevelPlayMovie_ForegroundThread_MovieCallBack);
    Gameloop_WaitLoadLevelDone(screen, true, heap, size);
    if (!duringLoad)
        player.PlayMovie(heap, size, movie, MovieCallBack);
    if (!noHeap)
        g_pWorld->Return();
}
#endif
