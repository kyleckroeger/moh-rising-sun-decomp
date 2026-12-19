// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "ScriptTimers.h"
#include "ScriptStartup.h"
#include "TriggerObject.h"
#include "ObjCreate.h"
#include "ObjCreateFields.h"
#include "ObjCreateShapes.h"
#include "StringCRC.h"

void ForceUpdateProximityTriggerStatus(BSGO_Basic *, bool);
void DebugMsg(const char *, ...);

void *CreateDestructable(TriggerObject *trigger, int value, int type) {
    static const unsigned int CANISTER_LRG_CRC = GetStringCRC("1_global_Canister_Large");
    static const unsigned int CANISTER_MED_CRC = GetStringCRC("1_global_Canister_Medium");
    static const unsigned int CANISTER_SML_CRC = GetStringCRC("1_global_Canister_Small");
    if (type == CANISTER_LRG_CRC || type == CANISTER_MED_CRC || type == CANISTER_SML_CRC)
        return 0;
    int zero = 0;
    BSGO_Destructable *go = new BSGO_Destructable;
    AddObjectToList(go, (BSGO_Basic **)&g_pBoxList);
    CStaticObject *object = CStaticObjectFactory::AllocateStaticObject(type, -1, 0);
    CStaticObjectInterface *self = (CStaticObjectInterface *)object;
    CMatrix matrix;
    CMatrix *transform = &matrix;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    trigger->GetMatrix(*transform);
    self->SetTMLocalToWorld(*transform);
    CVolBox *box = (CVolBox *)AllocateBoxVolume();
    CStaticMesh *mesh = (CStaticMesh *)object->model;
    CVector3 a, b, c;
    mesh->GetBasis(a, b, c);
    box->SetWidth(2.0f * Length(a));
    box->halfSize[2] = 2.0f * Length(c) * 0.5f;
    box->SetDepth(2.0f * Length(b));
    Normalize(a);
    Normalize(b);
    Normalize(c);
    box->SetBasis(a, b, c);
    CVector3 center;
    mesh->GetCenter(center);
    box->SetCenter(center);
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, box);
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)0, box);
    CVolBox *world = (CVolBox *)AllocateBoxVolume();
    *world = *box;
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, world);
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)0, world);
    self->Init();
    g_scene.Add(*self, 0);
    go->target.Assign(self);
    go->proximityData[1] = zero;
    go->proximityData[0] = zero;
    go->proximityData[3] = zero;
    go->proximityData[2] = zero;
    if (trigger->HasField((char *)hitPoints))
        go->scriptData.hitPoints = trigger->GetInt((char *)hitPoints);
    else
        go->scriptData.hitPoints = 1.0f;
    if (trigger->GetChildScript()) {
        CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData.scriptState);
        self->SetScript(go->script);
        BSObjectTriggerEvent(go->script, 41, (void *)value, 0, true);
    } else {
        CVector3 position;
        trigger->GetPosition(position);
        DebugMsg((char *)missingChild, (int)position.x, (int)position.y, (int)position.z);
        // The target emits nine additional diagnostic calls.
#define REPEAT DebugMsg((char *)repeatMissingChild, (int)position.x, (int)position.y, (int)position.z);
        REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT
#undef REPEAT
    }
    ForceUpdateProximityTriggerStatus(go, true);
    return go;
}
