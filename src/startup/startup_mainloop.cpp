// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#define SCENE_NODE_MEMBERS // Must precede the first include of SceneNode.h.
#include "CameraConstruction.h"
#include "StartupStorage.h"
#include "ViewportConstruction.h"

// This unit uses only the factory constructors and their measured symbol sizes.
struct CAnimObjectFactory {
    CAnimObjectFactory();
    unsigned int storage[0xb0 / 4];
};
struct CBulletFactory {
    CBulletFactory();
    unsigned int storage[0xe0 / 4];
};
struct CWeaponFactory {
    CWeaponFactory();
    unsigned int storage[0x50 / 4];
};

// The startup path constructs these objects without registering destructors.
// Use the complete allocation from the executable even when our constructor
// view describes only the front of the object.
template <class T, unsigned int Bytes> struct StartupSlot {
    typedef char Fits[sizeof(T) <= Bytes && __alignof__(T) <= __alignof__(unsigned int) ? 1 : -1];
    unsigned int storage[Bytes / sizeof(unsigned int)];
    StartupSlot() { new (StartupStorage(storage)) T; }
};

float g_frameDel = 1.0f;
CAnimObjectFactory g_AnimObjFactory;
CBulletFactory g_BulletFactory;
CWeaponFactory g_WeaponFactory;
// SceneNode.h declares the gameplay view under this same symbol.
StartupSlot<CScene, 0x170> sceneStorage __asm__("g_scene");
StartupSlot<CCamera, 0x2c0> g_camera;
ViewportConstruction g_viewport(0, 0, 640, 448);
ViewportConstruction g_mpViewports[7] = {};
