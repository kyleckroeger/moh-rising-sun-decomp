// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "ScriptTimers.h"
#include "ScriptStartup.h"
#include "TriggerObject.h"
#include "ObjCreate.h"
#include "ObjCreateFields.h"

class CStaticObjectFactory {
  public:
    static CStaticObject *AllocateStaticObject(int, int, PickupInfo *);
};

class CThrownObject;
CThrownObject *CreateSpecialThrownObject(TriggerObject *trigger, int type, int value) {
    CStaticObjectInterface *base = (CStaticObjectInterface *)CStaticObjectFactory::AllocateStaticObject(type, -1, 0);
    if (!base)
        return 0;
    CStaticObjectInterface *object = (CStaticObjectInterface *)base->AsThrownObject();
    object->Init();
    object->SetCollisionId((EClsnId)18);
    g_scene.Add(*object, 0);
    if (trigger && trigger->GetChildScript()) {
        int zero = 0;
        BSGO_Destructable *go = new BSGO_Destructable;
        go->target.Assign(object);
        go->proximityData[1] = zero;
        go->proximityData[0] = zero;
        go->proximityData[3] = zero;
        go->proximityData[2] = zero;
        go->scriptData.hitPoints = trigger->GetInt((char *)hitPoints);
        CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData.scriptState);
        object->SetScript(go->script);
        BSObjectTriggerEvent(go->script, 41, (void *)value, 0, false);
    }
    return (CThrownObject *)object;
}
