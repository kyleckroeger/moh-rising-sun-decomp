#pragma implementation "ScratchBuffer.h"
// AI-assisted reconstruction from GR8E69. The whole file; see docs/Animation.md and NOTICE.
#include "EAGLAnim/ScratchBuffer.h"

namespace EAGLAnim {
ScratchBuffer ScratchBufferHelper::mScratchBuffers[3];

// Stand-in for a function that the original linker dropped: only its allocation label is left.
inline void ScratchBuffer::AllocateBuffer(unsigned int size) {
    if (!mBuffer) {
        mBuffer = EAGLInternal::EAGLMalloc(size, "ScratchBuffer::mBuffer");
        mSize = size;
    }
    ++mRefCount;
}
inline void ScratchBuffer::FreeBuffer() {
    --mRefCount;
    if (mBuffer && mRefCount <= 0) {
        EAGLInternal::EAGLFree(mBuffer, mSize);
        mBuffer = 0;
    }
}
inline ScratchBuffer &ScratchBuffer::GetScratchBuffer(int i) { return ScratchBufferHelper::mScratchBuffers[i]; }
} // namespace EAGLAnim
