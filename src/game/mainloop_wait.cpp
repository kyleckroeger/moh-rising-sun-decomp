// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"
#include "MovieLoad.h"
#include "Shell.h"

extern int g_bAudioIsDone;
extern "C" void THREAD_yieldticks(int);
extern "C" void SYNCTASK_run(int);

void SetupSpecificHeap(void *, int);
void ReleaseSpecificHeap();
void TLT_ForceLoadFileNormalLocked(bool);

bool MovieCallBack(CMoviePlayer *movie) {
    if (movie->allowSkip) {
        g_inputMgr.Update(1.0f);
        // Recheck the device count after each pair of button tests.
        CInputManager *input;
        for (int i = 0; i < (unsigned char)(input = &g_inputMgr)->GetNumDevices(); ++i)
            if (input->GetValue(i, 112) || input->GetValue(i, 119))
                return false;
    }
    return true;
}

bool LoadLevelPlayMovie_ForegroundThread_MovieCallBack(CMoviePlayer *movie) {
    LoadLevelPlayMovie_ForegroundThread();
    return MovieCallBack(movie);
}

void Gameloop_WaitLoadLevelStart(CStaticScreen *) {
    g_bAudioIsDone = 0;
    while (!g_bAudioIsDone) {
        SYNCTASK_run(0);
        THREAD_yieldticks(1);
        LoadLevelPlayMovie_ForegroundThread();
    }
}

void Gameloop_WaitLoadLevelDone(CStaticScreen *screen, bool draw, void *heap, int size) {
    if (g_GameLoop.state != 5) {
        if (draw) {
            SetupSpecificHeap(heap, size);
            TLT_ForceLoadFileNormalLocked(true);
            screen->DrawScreens();
            TLT_ForceLoadFileNormalLocked(false);
            ReleaseSpecificHeap();
        }
        while (g_GameLoop.state != 5) {
            SYNCTASK_run(0);
            THREAD_yieldticks(1);
            LoadLevelPlayMovie_ForegroundThread();
            screen->DrawLoadingProgress(g_GameLoop.progress, g_GameLoop.label);
        }
    }
}
