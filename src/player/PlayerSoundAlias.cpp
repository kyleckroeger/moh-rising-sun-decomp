// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
#include "SoundPlaybackInit.h"
#include "Moh3SoundEvents.h"
#include "SceneNode.h"

inline SceneNodeSoundEmitter::SceneNodeSoundEmitter() {}

static void PlaySoundAlias(ISceneNode *node, unsigned int alias) {
    SoundAliasEvent instance;
    SoundAliasEvent &event = instance;
    SceneNodeSoundEmitter emitter;
    CVector3 position;
    if (node) {
        node->GetPosition(position);
        emitter.SetSceneNode(node);
        event.emitter = &emitter;
    }
    event.alias = alias;
    event.SoundAliasEvent::SendEvent();
}
