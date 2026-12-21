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

class IGameObject {
  public:
    unsigned char unknown_0[4];
    virtual ~IGameObject() {}
};

// Scoped moving-node storage through the secondary table at +0x38.
class ActorMovingNode : public IMovingSceneNode {
  public:
    int field_18, field_1c;
    void *lowX, *highX, *lowY, *highY;
    int field_30, field_34;
    ActorMovingNode()
        : field_18(0), field_1c(0), lowX(0), highX(0), lowY(0), highY(0), field_30(0), field_34(0) {}
};

// All observed calls use the default. A defaulted initial matrix is a
// working model for member construction across soldier and weapon callers.
// The type and behavior of any non-default argument are unconfirmed.
struct ActorTransform : public CMatrix {
    ActorTransform(const CMatrix *initial = 0) {
        if (!s_ClassInit) InitClass();
        if (initial) CMatrix::operator=(*initial);
    }
};

#endif
