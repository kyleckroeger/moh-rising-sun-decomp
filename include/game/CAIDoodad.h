// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// Owned by a game object; its first word is its filter.
#ifndef GAME_CAIDOODAD_H
#define GAME_CAIDOODAD_H
class CAIObject;
class CAIFilterObject;
class ISceneNode;

class CAIDoodad {
  public:
    CAIDoodad();
    virtual ~CAIDoodad();
    virtual ISceneNode *GetSceneNode() const;
    virtual CAIObject *GetAIObject() const = 0;
    void Init();
    CAIFilterObject *filter;
};

#endif
