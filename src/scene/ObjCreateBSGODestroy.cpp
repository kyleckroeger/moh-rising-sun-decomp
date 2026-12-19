// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original objcreate.cpp.
#include "SceneObjects.h"
#include "ScriptPool.h"
#include "ScriptTimers.h"
#include "ObjCreate.h"

class CAnimObjectFactory {
  public:
    void ReleaseObject(CAnimObject *);
};
extern CAnimObjectFactory g_AnimObjFactory;
void DestroyBSObject(BSObject *);
void FreeBoxVolume(void *);
class CStaticObjectFactory {
  public:
    static void DeallocateStaticObject(CStaticObject *);
};
class CPlayerObject {
  public:
    void CleanUp();
};

void *BSGO_Destructable::operator new(unsigned int) { return g_pObjectAllocators[0].GetFreeElement(1); }
void *BSGO_Soldier::operator new(unsigned int) { return g_pObjectAllocators[1].GetFreeElement(1); }
void *BSGO_Tank::operator new(unsigned int) { return g_pObjectAllocators[1].GetFreeElement(1); }
void *BSGO_Anim::operator new(unsigned int) { return g_pObjectAllocators[1].GetFreeElement(1); }
void BSGO_Destructable::operator delete(void *p) { g_pObjectAllocators[0].FreeElement(p); }
void BSGO_Soldier::operator delete(void *p) { g_pObjectAllocators[1].FreeElement(p); }
void BSGO_Tank::operator delete(void *p) { g_pObjectAllocators[1].FreeElement(p); }
void BSGO_Anim::operator delete(void *p) { g_pObjectAllocators[1].FreeElement(p); }

void BSGO_Soldier::Destroy() {
    g_numActiveSoldiers--;
    WeakPtr<CSoldierObject, 8> *b = &target;
    RemoveObjectFromList(this, (BSGO_Basic **)&g_pGermanList);
    ISceneNode *node = (ISceneNode *)b->GetSubject();
    g_scene.Remove(*node);
    ((CAnimObjectInterface *)b->GetSubject())->CleanUp();
    g_AnimObjFactory.ReleaseObject((CAnimObject *)b->GetSubject());
    DestroyBSObject(script);
    script = 0;
    target.Assign(0);
    delete this;
}

void BSGO_Anim::Destroy() {
    RemoveObjectFromList(this, (BSGO_Basic **)&g_pAnimatedMechList);
    WeakPtr<CAnimObject, 8> *b = &target;
    ISceneNode *node = (ISceneNode *)b->GetSubject();
    g_scene.Remove(*node);
    ((CAnimObjectInterface *)b->GetSubject())->CleanUp();
    g_AnimObjFactory.ReleaseObject((CAnimObject *)b->GetSubject());
    DestroyBSObject(script);
    script = 0;
    target.Assign(0);
    delete this;
}

void BSGO_Tank::Destroy() {
    RemoveObjectFromList(this, (BSGO_Basic **)&g_pTankList);
    WeakPtr<CHierObject, 8> *b = &target;
    g_scene.Remove(*((ISceneNode *)b->GetSubject()));
    ((CStaticObjectInterface *)b->GetSubject())->CleanUp();
    DestroyBSObject(script);
    script = 0;
    target.Assign(0);
    delete this;
}

void BSGO_Destructable::Destroy() {
    RemoveObjectFromList(this, (BSGO_Basic **)&g_pBoxList);
    WeakPtr<ISceneNode, 8> *b = &target;
    g_scene.Remove(*b->Get());
    int local = b->Get()->GetLocalBoundingVolume((ISceneNode::EVolumeType)3);
    if (local)
        FreeBoxVolume((void *)local);
    int world = b->Get()->GetWorldBoundingVolume((ISceneNode::EVolumeType)3);
    if (world && world != local)
        FreeBoxVolume((void *)world);

    switch (script->nativeObject->GetNativeBindingType()) {
    case 2:
        {
            WeakPtr<ISceneNode, 8> *current = &target;
            g_pEnvModMechAllocator.FreeElement(current->Get());
        }
        break;
    case 1:
    case 4:
        {
            WeakPtr<ISceneNode, 8> *current = &target;
            CStaticObjectFactory::DeallocateStaticObject((CStaticObject *)current->Get());
        }
        break;
    }
    DestroyBSObject(script);
    script = 0;
    target.Assign(0);
    delete this;
}

void BSGO_Player::Destroy() {
    ((CPlayerObject *)sceneNode)->CleanUp();
    DestroyBSObject(script);
    script = 0;
    sceneNode = 0;
}
