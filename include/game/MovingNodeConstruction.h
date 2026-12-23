// AI-assisted GR8E69 lifetime views. See docs/SceneObjects.md and docs/Bullets.md.
#ifndef GAME_MOVING_NODE_CONSTRUCTION_H
#define GAME_MOVING_NODE_CONSTRUCTION_H
#pragma interface
#include "SceneNode.h"
#include "CMatrix.h"

class CObjectFadeManager {
  public:
    CObjectFadeManager();
    unsigned char storage[16];
};

#include "IGameObject.h"

#ifdef SCENE_NODE_MEMBERS
typedef IMovingSceneNode ActorMovingNode;
#else
// Scoped moving-node storage through the secondary table at +0x38.
class ActorMovingNode : public IMovingSceneNode {
  public:
    int field_18, field_1c;
    void *lowX, *highX, *lowY, *highY;
    int field_30, field_34;
    ActorMovingNode()
        : field_18(0), field_1c(0), lowX(0), highX(0), lowY(0), highY(0), field_30(0), field_34(0) {}
};
#endif

// Inferred: one default constructor with a flag. CCamera's two transforms pass true and start as the identity.
struct ActorTransform : public CMatrix {
    ActorTransform(bool identity = false) {
        if (!s_ClassInit) InitClass();
        if (identity) GetSlot(0);
    }
};

#endif
