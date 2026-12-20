// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "CMatrix.h"
#include "StartupStorage.h"

extern CVector3 g_CameraPosition;
extern CMatrix g_WorldToCamera;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_CameraPosition)) CVector3(0.0f, 0.0f, 0.0f);
        CMatrix &world = g_WorldToCamera;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        world.GetSlot(0);
    }
}

GAME_STARTUP("_7CCamera.ASPECT_4x3");
