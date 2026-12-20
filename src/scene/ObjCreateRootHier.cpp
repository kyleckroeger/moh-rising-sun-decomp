// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "ScriptTimers.h"
#include "ScriptStartup.h"
#include "TriggerObject.h"
#include "ObjCreate.h"
#include "ObjCreateFields.h"
#include "ObjCreateShapes.h"

// The observer units provide the weak-pointer tables and event handlers.
extern template class WeakPtr<CHierObject, 8>;

void ForceUpdateProximityTriggerStatus(BSGO_Basic *, bool);

class TankSetup : public CStaticObjectInterface {
  public:
    virtual void InitAI();
};

// The script caller reads the script pointer at word two of this binding.
int *CreateRootHierObject(TriggerObject *trigger, int value, int, int type) {
    BSGO_Tank *go = new BSGO_Tank;
    AddObjectToList(go, (BSGO_Basic **)&g_pTankList);
    CHierObject *object = ((ISceneNode *)CStaticObjectFactory::AllocateStaticObject(type, 0, 0))->AsHierObject();
    CTankObject *tank = ((CStaticObjectInterface *)object)->AsHierTankObject();
    CMatrix matrix;
    CMatrix *transform = &matrix;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    trigger->GetMatrix(*transform);
    ((CStaticObjectInterface *)object)->SetTMLocalToWorld(*transform);
    CVolBox *box = (CVolBox *)AllocateBoxVolume();
    CStaticMesh *mesh = (CStaticMesh *)((CStaticObject *)object)->model;
    CVector3 a, b, c, center;
    mesh->GetBasis(a, b, c);
    mesh->GetCenter(center);
    if (tank) {
        Length(a); // The result is unused in the original too.
        center.y += 0.1f * Length(c);
        center.z += -0.1f * Length(b);
        box->SetWidth(1.8f * Length(a));
        // The height is halved before storage.
        box->halfSize[2] = 1.9f * Length(c) * 0.5f;
        box->SetDepth(1.6f * Length(b));
    } else {
        box->SetWidth(2.0f * Length(a));
        box->halfSize[2] = 2.0f * Length(c) * 0.5f;
        box->SetDepth(2.0f * Length(b));
    }
    Normalize(a);
    Normalize(b);
    Normalize(c);
    box->SetBasis(a, b, c);
    box->SetCenter(center);
    ((CStaticObject *)object)->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, box);
    ((CStaticObject *)object)->SetLocalBoundingVolume((ISceneNode::EVolumeType)0, box);
    CVolBox *world = (CVolBox *)AllocateBoxVolume();
    *world = *box;
    ((CStaticObject *)object)->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, world);
    ((CStaticObject *)object)->SetWorldBoundingVolume((ISceneNode::EVolumeType)0, world);
    transform->GetSlot(0);
    CVector3 position;
    trigger->GetPosition(position);
    object->Init(object, 0, 0, 0, position);
    g_scene.Add(*(ISceneNode *)object, 0);
    go->target.Assign((ISubject *)object);
    go->proximityData[1] = 0;
    go->proximityData[0] = 0;
    go->proximityData[3] = 0;
    go->proximityData[2] = 0;
    go->scriptData.hitPoints = trigger->GetInt((char *)hitPoints);
    CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData.scriptState);
    ((CStaticObjectInterface *)object)->SetScript(go->script);
    BSObjectTriggerEvent(go->script, 41, (void *)value, 0, false);
    if (tank) {
        ((CStaticObjectInterface *)tank)->SetCollisionId((EClsnId)23);
        tank->AddWeapon(0, trigger->GetCRC((char *)weapon1));
        tank->AddWeapon(1, trigger->GetCRC((char *)weapon2));
        tank->AddWeapon(2, trigger->GetCRC((char *)weapon3));
        ((TankSetup *)tank)->InitAI();
    }
    ForceUpdateProximityTriggerStatus(go, true);
    return (int *)go;
}
