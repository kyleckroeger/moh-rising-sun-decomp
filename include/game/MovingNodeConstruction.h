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

// Inferred: one default constructor with a flag. CCamera's two transforms pass true and start as the identity.
struct ActorTransform : public CMatrix {
    ActorTransform(bool identity = false) {
        if (!s_ClassInit) InitClass();
        if (identity) GetSlot(0);
    }
};

#endif
