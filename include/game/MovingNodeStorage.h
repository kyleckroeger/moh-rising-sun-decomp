// AI-assisted scoped GR8E69 view. See docs/Rendering.md.
#ifndef GAME_MOVING_NODE_STORAGE_H
#define GAME_MOVING_NODE_STORAGE_H
#pragma interface
#include "SceneNode.h"
#include "SceneNodeFields.h"
class MovingNodeStorage : public IMovingSceneNode {
  protected:
    MovingNodeStorage() {}
    SceneNodeField word18, word1c, word20, word24, word28, word2c, word30, word34;
};
#endif
