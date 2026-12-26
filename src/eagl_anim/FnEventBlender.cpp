// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#pragma implementation "EventBlend.h"
#include "EAGLAnim/EventBlend.h"

namespace EAGLAnim {
void FnEventBlender::Eval(float previous, float current, float *dofs) {
    if (current <= blendStart) {
        first->Eval(previous - firstStart, current - firstStart, dofs);
    } else if (current >= blendEnd) {
        second->Eval(previous - secondStart, current - secondStart, dofs);
    } else {
        switch (mode) {
        case 0:
            first->Eval(previous - firstStart, current - firstStart, dofs);
            break;
        case 1:
            second->Eval(previous - secondStart, current - secondStart, dofs);
            break;
        default:
            first->Eval(previous - firstStart, current - firstStart, dofs);
            second->Eval(previous - secondStart, current - secondStart, dofs);
            break;
        }
    }
}
} // namespace EAGLAnim

namespace EAGLAnim {
FnEventBlender::~FnEventBlender() {}
void FnEventBlender::operator delete(void *p, unsigned int bytes) {
    EAGLInternal::EAGLFree(p, bytes);
}
} // namespace EAGLAnim
