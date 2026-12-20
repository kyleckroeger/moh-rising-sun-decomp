// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#pragma implementation "PoseAdapters.h"
#include "EAGLAnim/PoseAdapters.h"
namespace EAGLAnim {
FnGraft::~FnGraft() {}
void FnGraft::Eval(float previous, float current, float *dofs) {
    for (int i = 0; i < count; i++) {
        children[i]->Eval(previous, current, dofs);
    }
}
FnPoseMirror::~FnPoseMirror() {}
void FnPoseMirror::Eval(float previous, float current, float *dofs) {
    if (enabled) {
        source->Eval(previous, current, scratch);
        skeleton->MirrorPose(scratch, dofs, local, 0);
    } else {
        source->Eval(previous, current, dofs);
    }
}
bool FnPoseMirror::EvalSQT(float current, float *dofs, const BoneMask *mask) {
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
} // namespace EAGLAnim
