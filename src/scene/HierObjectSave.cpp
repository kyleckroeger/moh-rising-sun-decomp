// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original hierobject.cpp; member names are descriptive.
#include "SceneObjects.h"
#include "ObserverTypes.h"
#include "GameSettings.h"

void CHierObject::SerializeSaveData() {
    CVector3 position;
    CVector3 *savedPosition = &position;
    CQuaternion rotation;
    ((ISceneNode *)this)->GetPosition(*savedPosition);
    GetRotation(rotation);
    g_GameSettings.SerializeValue(*savedPosition);
    g_GameSettings.SerializeValue(rotation);
    ((IMovingSceneNode *)this)->SetPosition(*savedPosition);
    SetRotation(rotation);
    if (g_GameSettings.SerializingIn())
        attachOffset = *savedPosition;
}

int CHierObject::GetObjectType() const { return 8; }
CHierObject *CHierObject::AsHierObject() { return this; }
const CHierObject *CHierObject::AsHierObject() const { return this; }
int CHierObject::SetAnimationState(const char *, int) { return 0; }
