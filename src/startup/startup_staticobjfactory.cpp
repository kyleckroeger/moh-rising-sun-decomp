// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "FactoryAllocation.h"

extern "C" void constructFactory(CGameObjectFactory *) __asm__("__18CGameObjectFactory");
extern CGameObjectFactory StaticObjectFactory __asm__("_20CStaticObjectFactory.m_StaticObjectFactory");
extern CGameObjectFactory ThrownObjectFactory __asm__("_20CStaticObjectFactory.m_ThrownObjectFactory");
extern CGameObjectFactory RecycledThrownObjectFactory __asm__("_20CStaticObjectFactory.m_RecycledThrownObjectFactory");
extern CGameObjectFactory AttachObjectFactory __asm__("_20CStaticObjectFactory.m_AttachObjectFactory");
extern CGameObjectFactory HierObjectFactory __asm__("_20CStaticObjectFactory.m_HierObjectFactory");
extern CGameObjectFactory HierAnimObjectFactory __asm__("_20CStaticObjectFactory.m_HierAnimObjectFactory");
extern CGameObjectFactory TankObjectFactory __asm__("_20CStaticObjectFactory.m_TankObjectFactory");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        constructFactory(&StaticObjectFactory);
        constructFactory(&ThrownObjectFactory);
        constructFactory(&RecycledThrownObjectFactory);
        constructFactory(&AttachObjectFactory);
        constructFactory(&HierObjectFactory);
        constructFactory(&HierAnimObjectFactory);
        constructFactory(&TankObjectFactory);
    }
}

GAME_STARTUP("InitMesh__14CAnyStaticMeshPvb");
