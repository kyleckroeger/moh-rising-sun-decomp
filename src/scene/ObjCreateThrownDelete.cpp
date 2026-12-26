// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original objcreate.cpp.
#include "SceneObjects.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "BSGameObject.h"
#include "ObjCreate.h"
#include "Thrown.h"

class CStaticObjectFactory {
  public:
    static void DeallocateStaticObject(CStaticObject *);
};
void DestroyBSObject(BSObject *);

void DeleteSpecialThrownObject(CThrownObject *object) {
    object->CleanUp();
    BSObject *script = object->GetScriptObject();
    if (script) {
        BSGO_Basic *gameObject = script->gameObject.operator->();
        if (gameObject)
            delete gameObject;
        DestroyBSObject(script);
    }
    CStaticObjectFactory::DeallocateStaticObject(object);
}
