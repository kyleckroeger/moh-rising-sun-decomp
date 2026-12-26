// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. CStaticObjectFactory: the pools of the static object
// classes. All names here come from the symbols.
#ifndef GAME_STATIC_OBJECT_FACTORY_H
#define GAME_STATIC_OBJECT_FACTORY_H
#include "GameObjectFactory.h"
class CStaticMesh;
class CStaticObject;
class PickupInfo;
struct MotionData;
class CStaticObjectFactory {
  public:
    static void Init();
    static void Shutdown();
    static void Reset();
    // An object of a template's type; the second argument is the template's variant, or -1.
    static CStaticObject *AllocateStaticObject(int, int, PickupInfo *);
    static void DeallocateStaticObject(CStaticObject *);
    static CStaticMesh *GetStaticMesh(int, int);
    static MotionData *GetMotionData(int, int);
    static bool DoesHelmetTypeStopBullets(int);

    static CGameObjectFactory m_StaticObjectFactory;
    static CGameObjectFactory m_ThrownObjectFactory;
    static CGameObjectFactory m_RecycledThrownObjectFactory;
    static CGameObjectFactory m_AttachObjectFactory;
    static CGameObjectFactory m_HierObjectFactory;
    static CGameObjectFactory m_HierAnimObjectFactory;
    static CGameObjectFactory m_TankObjectFactory;
};
extern CStaticObject *g_pStaticObjectGrenade, *g_pStaticObjectBazooka, *g_pStaticObjectStickGrenade,
    *g_pStaticObjectKnife, *g_pStaticObjectWrench;
#endif
