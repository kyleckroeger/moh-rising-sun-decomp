// Scoped GR8E69 views. See docs/Animation.md.
#ifndef GAME_EAGL_ANIM_POSE_ADAPTERS_H
#define GAME_EAGL_ANIM_POSE_ADAPTERS_H
#pragma interface
#include "Skeleton.h"
namespace EAGLAnim {
class FnGraft : public FnAnim {
  public:
    FnGraft();
    static void operator delete(void *, unsigned int);
    virtual ~FnGraft();
    virtual void Eval(float, float, float *);
    FnAnim **children;
    int count;
};
class FnPoseMirror : public FnAnim {
  public:
    FnPoseMirror();
    static void operator delete(void *, unsigned int);
    virtual ~FnPoseMirror();
    virtual void Eval(float, float, float *);
    virtual bool EvalSQT(float, float *, const BoneMask *);
    FnAnim *source;
    Skeleton *skeleton;
    float *scratch;
    bool local;
    bool enabled;
};
} // namespace EAGLAnim
#endif
