// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#define FN_STATELESS_CALLED
#include "EAGLAnim/FnStatelessQ.h"
namespace EAGLAnim {
void StatelessQ::InitAnimMemoryMap(AnimMemoryMap *anim) {
    // Populate just the vtable word in each preallocated 24-byte prefix.
    {
        FnStatelessQ temp;
        unsigned int *prefix = reinterpret_cast<unsigned int *>(anim) - 6;
        *prefix = *reinterpret_cast<unsigned int *>(&temp);
    }
    StatelessQ *q = static_cast<StatelessQ *>(anim);
    if (q->mF3Ptr) {
        AnimMemoryMap *child = reinterpret_cast<AnimMemoryMap *>(q->mF3Ptr);
        FnStatelessF3 *fn = reinterpret_cast<FnStatelessF3 *>(child) - 1;
        {
            FnStatelessF3 temp;
            *reinterpret_cast<unsigned int *>(fn) = *reinterpret_cast<unsigned int *>(&temp);
        }
        fn->SetAnimMemoryMap(child);
        q->mF3Ptr = fn;
    }
}
} // namespace EAGLAnim
