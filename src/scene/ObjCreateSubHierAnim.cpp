// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original objcreate.cpp.
#include "SceneObjects.h"
#include "SceneNode.h"
#include "StaticObjectFactory.h"
#include "AnimObjectFactory.h"


void CreateSubHierAnimObject(CHierObject *parent, int sub, int index, unsigned int attachment, int, int type, int animation) {
    BSObject *script = (BSObject *)((ISceneNode *)parent)->GetScriptObject();
    CAnimObject *anim = g_AnimObjFactory.AllocateObject(animation, AnimClass);
    ISceneNode *node = (ISceneNode *)CStaticObjectFactory::AllocateStaticObject(type, sub, 0);
    CHierAnimObject *object = (CHierAnimObject *)node->AsHierObject();
    object->SetScript(script);
    g_scene.Add(*(ISceneNode *)anim, (ISceneNode *)parent);
    CVector3 offset(0.0f, 0.0f, 0.0f);
    object->Init(parent, sub, index, attachment, offset, anim);
}
