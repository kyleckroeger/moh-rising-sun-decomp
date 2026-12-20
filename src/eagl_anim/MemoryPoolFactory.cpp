// AI-assisted GR8E69 reconstruction using the CC0 animation reference names. See docs/Animation.md.
#include "EAGLAnim/RawPoseChannel.h"
#include "EAGLAnim/FnRawEventChannel.h"
#include "EAGLAnim/RawLinearChannel.h"
#include "EAGLAnim/FnCycle.h"
#include "EAGLAnim/EventBlend.h"
#include "EAGLAnim/PoseAdapters.h"
#include "EAGLAnim/FnPoseBlender.h"
#include "EAGLAnim/FnRunBlender.h"
#include "EAGLAnim/FnTurnBlender.h"
#include "EAGLAnim/DeltaChan.h"
#include "EAGLAnim/FnPhaseChan.h"
#include "EAGLAnim/CompoundChannel.h"
#include "EAGLAnim/RawStateChan.h"
#include "EAGLAnim/FnCsisEventChannel.h"

inline void *operator new(unsigned int, void *storage) {
    return storage;
}

namespace EAGLAnim {
// These five constructors are external calls here. Only the base and pool
// slot size are needed for placement into the manager's existing storage.
// The evaluation units provide the full channel layouts.
class FnDeltaQ : public FnAnimMemoryMap {
  public:
    FnDeltaQ();

  private:
    unsigned char data[48 - sizeof(FnAnimMemoryMap)];
};
class FnDeltaQFast : public FnAnimMemoryMap {
  public:
    FnDeltaQFast();

  private:
    unsigned char data[64 - sizeof(FnAnimMemoryMap)];
};
class FnDeltaSingleQ : public FnAnimMemoryMap {
  public:
    FnDeltaSingleQ();

  private:
    unsigned char data[48 - sizeof(FnAnimMemoryMap)];
};
class FnDeltaF3 : public FnAnimMemoryMap {
  public:
    FnDeltaF3();

  private:
    unsigned char data[48 - sizeof(FnAnimMemoryMap)];
};
class FnDeltaF1 : public FnAnimMemoryMap {
  public:
    FnDeltaF1();

  private:
    unsigned char data[48 - sizeof(FnAnimMemoryMap)];
};

inline FnKeyDeltaChan::FnKeyDeltaChan()
    : mPrevKey(-1), mPrevValues(0), mNumDofs(0), mDofMask(0), mBoneMask(0) {}
inline FnRawPoseChannel::FnRawPoseChannel() : mInterp(true) {
    mType = static_cast<AnimTypeId::Type>(0);
}
inline FnRawEventChannel::FnRawEventChannel() : mCurrentIdx(0), mCurrentTime(0.0f) {
    mType = static_cast<AnimTypeId::Type>(1);
}
inline FnRawLinearChannel::FnRawLinearChannel() : mInterp(true) {
    mType = static_cast<AnimTypeId::Type>(2);
}
inline FnCycle::FnCycle() {
    mType = static_cast<AnimTypeId::Type>(3);
}
inline FnEventBlender::FnEventBlender() {
    mType = static_cast<AnimTypeId::Type>(4);
}
inline FnGraft::FnGraft() {
    mType = static_cast<AnimTypeId::Type>(5);
}
inline FnPoseMirror::FnPoseMirror() : source(0), skeleton(0), local(false), enabled(true) {
    mType = static_cast<AnimTypeId::Type>(7);
}
inline FnPoseBlender::FnPoseBlender() : mSkeleton(0), mAlignRootBoneIdx(-1) {
    mPose[0] = mPose[1] = 0;
    mResetBuffers[0] = mResetBuffers[1] = false;
    mType = static_cast<AnimTypeId::Type>(6);
}
inline FnDeltaLerpChan::FnDeltaLerpChan() {
    mType = static_cast<AnimTypeId::Type>(10);
}
inline FnDeltaQuatChan::FnDeltaQuatChan() {
    mType = static_cast<AnimTypeId::Type>(11);
}
inline FnKeyLerpChan::FnKeyLerpChan() {
    mType = static_cast<AnimTypeId::Type>(12);
}
inline FnKeyQuatChan::FnKeyQuatChan() {
    mType = static_cast<AnimTypeId::Type>(13);
}
inline FnPhaseChan::FnPhaseChan() : mIdx(0), mSampleRate(1) {
    mType = static_cast<AnimTypeId::Type>(14);
}
inline FnRawStateChan::FnRawStateChan() : mKeyIdx(0) {
    mType = static_cast<AnimTypeId::Type>(16);
}
inline FnCsisEventChannel::FnCsisEventChannel() : mCurrentIdx(0), mCurrentTime(0.0f) {
    mType = static_cast<AnimTypeId::Type>(24);
}

FnAnim *MemoryPoolManager::NewFnAnimAux(AnimTypeId::Type type) {
    void *storage = NewBlockByIdx(type);
    // Types 22 and 23 are embedded in mapped animation data. The map
    // overload handles those directly, along with the embedded pose type.
    switch (type) {
    case 0:
        new (storage) FnRawPoseChannel();
        break;
    case 1:
        new (storage) FnRawEventChannel();
        break;
    case 2:
        new (storage) FnRawLinearChannel();
        break;
    case 3:
        new (storage) FnCycle();
        break;
    case 4:
        new (storage) FnEventBlender();
        break;
    case 5:
        new (storage) FnGraft();
        break;
    case 6:
        new (storage) FnPoseBlender();
        break;
    case 7:
        new (storage) FnPoseMirror();
        break;
    case 8:
        new (storage) FnRunBlender();
        break;
    case 9:
        new (storage) FnTurnBlender();
        break;
    case 10:
        new (storage) FnDeltaLerpChan();
        break;
    case 11:
        new (storage) FnDeltaQuatChan();
        break;
    case 12:
        new (storage) FnKeyLerpChan();
        break;
    case 13:
        new (storage) FnKeyQuatChan();
        break;
    case 14:
        new (storage) FnPhaseChan();
        break;
    case 15:
        new (storage) FnCompoundChannel();
        break;
    case 16:
        new (storage) FnRawStateChan();
        break;
    case 17:
        new (storage) FnDeltaQ();
        break;
    case 18:
        new (storage) FnDeltaQFast();
        break;
    case 19:
        new (storage) FnDeltaSingleQ();
        break;
    case 20:
        new (storage) FnDeltaF3();
        break;
    case 21:
        new (storage) FnDeltaF1();
        break;
    case 24:
        new (storage) FnCsisEventChannel();
        break;
    }
    return static_cast<FnAnim *>(storage);
}
} // namespace EAGLAnim
