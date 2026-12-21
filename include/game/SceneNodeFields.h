// AI-assisted GR8E69 storage view. See docs/Rendering.md.
#ifndef GAME_SCENE_NODE_FIELDS_H
#define GAME_SCENE_NODE_FIELDS_H
// The same eight words are cleared after the visible IObserver prefix in several
// scene-node constructors. Their individual meanings are unknown.
struct SceneNodeField {
    unsigned int value;
    SceneNodeField() : value(0) {}
};
#endif
