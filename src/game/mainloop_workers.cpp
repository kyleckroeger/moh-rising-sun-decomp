// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"
#include "WorldObject.h"

extern "C" void THREAD_yieldticks(int);

void TLT_Async_Start();
int TLT_Async_Load();
float TLT_Async_PercentComplete();
const char *TLT_Async_CurrentFilename();

void LoadLevelPlayMovie_ForegroundThread() {
    int state = g_GameLoop.state;
    switch (state) {
    default:
    case 0:
        state = 1;
        break;
    case 1:
        TLT_Async_Start();
        state = 2;
        break;
    case 2: {
        float percent = TLT_Async_PercentComplete();
        const char *label = TLT_Async_CurrentFilename();
        Gameloop_Progress(percent * 0.6f, (char *)label);
        if (!TLT_Async_Load())
            state = 3;
        break;
    }
    case 3: {
        // Leave background entries to the worker. This table has no foreground entries.
        int index = g_GameLoop.fixup;
        int count = 11;
        if (index >= count)
            state = 4;
        else if (!g_FixupCallbacks[index].background) {
            g_FixupCallbacks[index].run();
            ++index;
        }
        g_GameLoop.fixup = index;
        Gameloop_Progress((float)index / (float)count * 0.2f + 0.6f, 0);
        break;
    }
    case 4: {
        float initial = 0.0f;
        if (g_pWorld->streaming > 0) {
            ((ISceneNode *)g_pWorld)->BeginUpdate(1.0f);
            float percent = g_pWorld->compartmentCount ?
                g_pWorld->progress / (float)(g_pWorld->compartmentCount * 3) : initial;
            Gameloop_Progress(percent * 0.2f + 0.8f, "Compartments");
        } else {
            state = 5;
        }
        break;
    }
    case 5:
        break;
    }
    g_GameLoop.state = state;
}

void LoadLevelPlayMovie_BackgroundThread(ThreadJob &) {
    while (g_GameLoop.state != 5) {
        if (g_GameLoop.state == 3) {
            int index = g_GameLoop.fixup;
            int count = 11;
            if (index < count && g_FixupCallbacks[index].background) {
                g_FixupCallbacks[index++].run();
                g_GameLoop.fixup = index;
            }
        }
        THREAD_yieldticks(20);
    }
}
