// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "ScriptTimers.h"
#include "ScriptStartup.h"
#include "TriggerObject.h"
#include "ObjCreate.h"
#include "ObjCreateFields.h"
#include "CollisionVolume.h"
#include "Sphere.h"
#include "BoxSetters.h"
#include "ScriptPool.h"
#include "PlacementNew.h"

static const char proximityType[16] __attribute__((section(".rodata.proximity"), aligned(4))) = "ProximityType";
static const char proximity1[12] __attribute__((section(".rodata.proximity"), aligned(4))) = "Proximity1";
static const char proximity3[12] __attribute__((section(".rodata.proximity"), aligned(4))) = "Proximity3";
static const char proximity2[12] __attribute__((section(".rodata.proximity"), aligned(4))) = "Proximity2";
void DebugMsg(const char *, ...);
void *AllocateSphereVolume();
void *AllocateBoxVolume();

static inline void SetSphereCenter(CVolSphere *sphere, const CVector3 &center) {
    sphere->center = center;
}

void *CreateCollisionVolume(TriggerObject *trigger, int value) {
    CMatrix matrix;
    CMatrix *transform = &matrix;
    BSGO_Destructable *go = new BSGO_Destructable;
    AddObjectToList(go, (BSGO_Basic **)&g_pBoxList);
    CCollisionVolume *node = new (g_pEnvModMechAllocator.GetFreeElement(1)) CCollisionVolume;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    trigger->GetMatrix(*transform);
    IVolume *volume = 0;
    if (trigger->GetInt((char *)proximityType) == 0) {
        CVolSphere *sphere = (CVolSphere *)AllocateSphereVolume();
        sphere->SetRadius(trigger->GetFloat((char *)proximity1));
        SetSphereCenter(sphere, CVector3(0.0f, 0.0f, 0.0f));
        sphere->TransformedCopy(*sphere, *transform);
        volume = sphere;
    } else if (trigger->GetInt((char *)proximityType) == 2) {
        CVolBox *box = (CVolBox *)AllocateBoxVolume();
        box->SetWidth(trigger->GetFloat((char *)proximity1));
        box->SetDepth(-trigger->GetFloat((char *)proximity3));
        box->SetHeight(trigger->GetFloat((char *)proximity2) * 0.5f);
        box->SetCenter(CVector3(0.0f, 0.0f, 0.0f));
        box->SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
        box->TransformedCopy(*box, *transform);
        volume = box;
    }
    node->Init(volume, &matrix, (EClsnId)12);
    g_scene.Add(*node, 0);
    go->target.Assign(node);
    go->scriptData.hitPoints = trigger->GetInt((char *)hitPoints);
    if (trigger->GetChildScript()) {
        CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData.scriptState);
        node->SetScript(go->script);
        BSObjectTriggerEvent(go->script, 41, (void *)value, 0, false);
    } else {
        CVector3 position;
        trigger->GetPosition(position);
        DebugMsg((char *)missingChild, (int)position.x, (int)position.y, (int)position.z);
        // The target emits nine additional diagnostic calls.
#define REPEAT DebugMsg((char *)repeatMissingChild, (int)position.x, (int)position.y, (int)position.z);
        REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT
#undef REPEAT
    }
    return go;
}
