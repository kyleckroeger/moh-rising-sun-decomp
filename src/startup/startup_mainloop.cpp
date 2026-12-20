// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#ifdef DECOMP_COMPARE
#include "StaticInitialization.h"
#include "CameraInit.h"
#include "LevelFactories.h"
#include "LoopViewport.h"

extern "C" void initializeAnimations(void *) __asm__("__18CAnimObjectFactory");
extern "C" void initializeBullets(void *) __asm__("__14CBulletFactory");
extern "C" void initializeWeapons(void *) __asm__("__14CWeaponFactory");
extern "C" void initializeScene(void *) __asm__("__6CScene");
extern CCamera g_camera;

static inline void InitViewport(CViewport &vp, float x, float y, float width, float height) {
    vp.left = x;
    vp.top = y;
    vp.right = x + width;
    vp.bottom = y + height;
    vp.width = width;
    vp.height = height;
    vp.view = 0;
    InitMatrix();
    vp.field60 = 0;
    vp.field64 = 1;
}

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        initializeAnimations(&g_AnimObjFactory);
        initializeBullets(&g_BulletFactory);
        initializeWeapons(&g_WeaponFactory);
        initializeScene(&g_scene);
        InitCamera(g_camera);
        InitViewport(g_viewport, 0, 0, 640, 448);
        CViewport *view = g_mpViewports;
        InitViewport(*view, 0, 0, 0, 0);
        InitViewport(*++view, 0, 0, 0, 0);
        InitViewport(*++view, 0, 0, 0, 0);
        InitViewport(*++view, 0, 0, 0, 0);
        InitViewport(*++view, 0, 0, 0, 0);
        InitViewport(*++view, 0, 0, 0, 0);
        InitViewport(*++view, 0, 0, 0, 0);
    }
}
#endif
