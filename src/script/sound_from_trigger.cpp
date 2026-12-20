// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "SoundEvents.h"
inline SoundAliasEvent::~SoundAliasEvent() {}
#include "Moh3SoundEvents.h"
#include "SoundManager.h"
#include "SceneNode.h"
#include "TriggerObject.h"

inline PositionSoundEmitter::PositionSoundEmitter() { x = 0.0f; y = 0.0f; z = 0.0f; }
inline PositionSoundEmitter::~PositionSoundEmitter() {}
inline SceneNodeSoundEmitter::SceneNodeSoundEmitter() {}

int PlaySoundFromTriggerOrObject2(TriggerObject *trigger, BSObject *owner, void *object,
                                  unsigned int alias, int param, CVector3 &offset, bool dialog) {
    ScriptSoundAliasEvent sound;
    ScriptDialogSoundAliasEvent voice;
    ScriptSoundAliasEvent *event = &sound;
    PositionSoundEmitter fixed;
    SceneNodeSoundEmitter attached;
    ISceneNode *node = (ISceneNode *)object;
    if (node) {
        if (node->AsSoldierObject() && dialog == true)
            event = &voice;
        attached.SetSceneNode(node);
        event->SetEmitter(&attached);
    } else {
        CVector3 position;
        trigger->GetPosition(position);
        position += offset;
        fixed.SetPosition(position);
        event->SetEmitter(&fixed);
    }
    event->alias = alias;
    event->field_10[0] = (int)owner;
    event->field_10[1] = param;
    int result = event->SendEvent();
    return result ? result : -12;
}
