#ifndef GAME_MOH_CORE_H
#define GAME_MOH_CORE_H
// AI-assisted scoped declarations for the GR8E69 Moh3.cpp startup and shutdown calls.
#include "LoopScreen.h"

struct KEYMAP;
class CScene;
// Names for the two virtual operations describe the observed call sites.
class Game {
  public:
    static Game *GetSingleton();
    virtual ~Game();
    virtual void Init() = 0;
    virtual void DeInit() = 0;
};
class CLight { public: static void InitClass(CScene *); static void ShutdownClass(); };
class CProjectileBullet { public: static void InitClass(CScreen *); static void ShutdownClass(); };
class CSkyBox { public: static void InitClass(); static void ShutdownClass(); };
class CSprite { public: static void InitClass(CScreen *); static void ShutdownClass(); };
class CCamera { public: static void InitClass(); static void ShutdownClass(); };
class CDrawContextEAGL { public: static void InitClass(); static void ShutdownClass(); };
class CCompartment { public: static void InitClass(CScreen *); };
class CStaticMesh { public: static void InitClass(CScreen *); };
class CAnimObject { public: static void InitClass(CScreen *); };
class CPlayerObject { public: static void InitClass(CScreen *, CCamera *); };
class CPSManager { public: static void Init(CScreen *, CScene *); };
class CFont { public: static void InitClass(CScreen *); static void ShutdownClass(); };
class CSoldierObject { public: static void InitClass(); };
class CFader { public: static void Init(); };
class CDestructorQueue { public: static void Init(); };
class CStaticScreen { public: void Init(CScreen *); };
class CInputManager { public: void Init(); void SetKeymap(unsigned char, KEYMAP *); void Shutdown(); };
extern CInputManager g_inputMgr;
#endif
