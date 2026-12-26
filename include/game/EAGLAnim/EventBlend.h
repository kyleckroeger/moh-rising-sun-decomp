// AI-assisted reconstruction of FnEventBlender from GR8E69. See docs/Animation.md.
#ifndef GAME_EAGL_ANIM_EVENT_BLEND_H
#define GAME_EAGL_ANIM_EVENT_BLEND_H
#pragma interface
#include "AnimCore.h"
namespace EAGLAnim {
class FnEventBlender : public FnAnim {
  public:
    FnEventBlender();
    virtual ~FnEventBlender();
    static void operator delete(void *, unsigned int);
    virtual void Eval(float, float, float *);
    FnAnim *first, *second;
    float firstStart, secondStart, blendStart, blendEnd, unknown_24;
    int mode;
};
} // namespace EAGLAnim
#endif
