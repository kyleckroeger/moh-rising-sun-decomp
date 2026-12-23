// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#ifdef DECOMP_COMPARE
#define SCENE_NODE_MEMBERS // Must precede the first include of SceneNode.h.
#include "StaticInitialization.h"
#include "CameraConstruction.h"
#include "LevelFactories.h"
#include "StartupStorage.h"
#include "ViewportConstruction.h"

extern "C" void initializeAnimations(void *) __asm__("__18CAnimObjectFactory");
extern "C" void initializeBullets(void *) __asm__("__14CBulletFactory");
extern "C" void initializeWeapons(void *) __asm__("__14CWeaponFactory");
extern "C" void initializeScene(void *) __asm__("__6CScene");
extern CCamera g_camera;

extern ViewportConstruction g_viewport;
extern ViewportConstruction g_mpViewports[7];

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        initializeAnimations(&g_AnimObjFactory);
        initializeBullets(&g_BulletFactory);
        initializeWeapons(&g_WeaponFactory);
        initializeScene(&g_scene);
        new (StartupStorage(g_camera)) CCamera;
        new (StartupStorage(g_viewport)) ViewportConstruction(0, 0, 640, 448);
        ViewportConstruction *view = g_mpViewports;
        new (StartupStorage(*view)) ViewportConstruction;
        new (StartupStorage(*++view)) ViewportConstruction;
        new (StartupStorage(*++view)) ViewportConstruction;
        new (StartupStorage(*++view)) ViewportConstruction;
        new (StartupStorage(*++view)) ViewportConstruction;
        new (StartupStorage(*++view)) ViewportConstruction;
        new (StartupStorage(*++view)) ViewportConstruction;
    }
}
#endif
