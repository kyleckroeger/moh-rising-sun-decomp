#ifndef GAME_LIGHT_VISITOR_H
#define GAME_LIGHT_VISITOR_H
// AI-assisted reconstruction from GR8E69. See docs/LightVolumes.md.
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "Light.h"
#include "SceneNode.h"

class CDestroyByID : public dwi::IVisitor<ISceneNode> {
  public:
    unsigned int id;
    int found;
    CDestroyByID(unsigned int value) : id(value), found(0) {}
    virtual ~CDestroyByID() {}
    void Reset() { found = 0; }
    int Found() const { return found; }
    bool Visit(ISceneNode &node) {
        CLight *light = node.AsLight();
        if (light && light->GetPropertyID() == id) {
            light->MarkForDestruction(1);
            found = 1;
            return true;
        }
        found = 0;
        return false;
    }
};

#endif
