// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#ifndef GAME_EAGL_ANIM_POSE_ADAPTERS_H
#define GAME_EAGL_ANIM_POSE_ADAPTERS_H
#include "Skeleton.h"
namespace EAGLAnim {
class FnGraft : public FnAnim {
  public:
    FnGraft() {
        mType = static_cast<AnimTypeId::Type>(5);
    }
    virtual ~FnGraft() {}
    static void operator delete(void *p, unsigned int size) { EAGLInternal::EAGLFree(p, size); }
    virtual void Eval(float previous, float current, float *dofs) {
        for (int i = 0; i < count; i++) {
            children[i]->Eval(previous, current, dofs);
        }
    }
    FnAnim **children;
    int count;
};
class FnPoseMirror : public FnAnim {
  public:
    FnPoseMirror() : source(0), skeleton(0), local(false), enabled(true) {
        mType = static_cast<AnimTypeId::Type>(7);
    }
    virtual ~FnPoseMirror() {}
    static void operator delete(void *p, unsigned int size) { EAGLInternal::EAGLFree(p, size); }
    virtual void Eval(float previous, float current, float *dofs) {
        if (enabled) {
            source->Eval(previous, current, scratch);
            skeleton->MirrorPose(scratch, dofs, local, 0);
        } else {
            source->Eval(previous, current, dofs);
        }
    }
    virtual bool EvalSQT(float current, float *dofs, const BoneMask *mask) {
        bool success;
        if (enabled) {
            success = source->EvalSQT(current, scratch, mask);
            if (success) {
                skeleton->MirrorPose(scratch, dofs, local, mask);
            }
        } else {
            success = source->EvalSQT(current, dofs, mask);
        }
        return success;
    }
    FnAnim *source;
    Skeleton *skeleton;
    float *scratch;
    bool local;
    bool enabled;
};
} // namespace EAGLAnim
#endif
