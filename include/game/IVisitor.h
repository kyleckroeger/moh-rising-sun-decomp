// AI-assisted scoped reconstruction; see docs/SceneNode.md. What a scene walk calls for each object. The header is
// inferred: the unit that owns the instance for ISceneNode has none of the strings SceneNode.h brings.
#ifndef GAME_IVISITOR_H
#define GAME_IVISITOR_H
namespace dwi {
template <class T> class IVisitor {
  public:
    virtual ~IVisitor() {}
    virtual bool Visit(T &) = 0;
};
}
#endif
