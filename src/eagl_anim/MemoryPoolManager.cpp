// AI-assisted reconstruction from GR8E69. The whole file; see docs/Animation.md and NOTICE.
#define FN_ANIM_SUPER_COPY
#include "EAGLAnim/RawPoseChannel.h"
#include "EAGLAnim/FnRawEventChannel.h"
#include "EAGLAnim/FnCsisEventChannel.h"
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
#include "EAGLAnim/AnimCore.h"
#include "EAGLAnim/StatelessQ.h"
#include "EAGLAnim/StatelessF3.h"
#include "EAGLAnim/PoseAnim.h"

inline void *operator new(unsigned int, void *storage) {
    return storage;
}

namespace EAGLAnim {
// Second definitions of five classes, kept on purpose: the original calls these constructors, and those in the real
// headers (FnDeltaQ.h and so on) are inline and would be expanded here. Only the base and the pool slot size matter.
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
inline FnEventBlender::FnEventBlender() {
    mType = static_cast<AnimTypeId::Type>(4);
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

void MemoryPoolManager::InitAnimMemoryMapAux(AnimMemoryMap *map) {
    switch (map->GetType().GetType()) {
    case AnimTypeId::ANIM_RAWPOSE:
        RawPoseChannel::InitAnimMemoryMap(map);
        break;
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        break;
    case AnimTypeId::ANIM_COMPOUND:
        CompoundChannel::InitAnimMemoryMap(map);
        break;
    case AnimTypeId::ANIM_STATELESSQ:
        StatelessQ::InitAnimMemoryMap(map);
        break;
    case AnimTypeId::ANIM_STATELESSF3:
        StatelessF3::InitAnimMemoryMap(map);
        break;
    case 16:
    case 17:
    case 18:
    case 19:
    case AnimTypeId::ANIM_DELTAF3:
    case AnimTypeId::ANIM_DELTAF1:
    case 24:
        break;
    case AnimTypeId::ANIM_POSEANIM:
        PoseAnim::InitAnimMemoryMap(map);
        break;
    }
}

MemoryPoolManager::~MemoryPoolManager() {}

unsigned int MemoryPoolManager::GetMemoryPoolUsageAux() { return gMemoryPoolFree - gMemoryPool; }

unsigned int MemoryPoolManager::GetFreePoolSizeAux() { return gMemoryPoolSize - GetMemoryPoolUsage(); }

void *MemoryPoolManager::NewBlockByIdxAux(unsigned short idx) {

    char *p = gFreeList[idx];
    if (p) {
        gFreeList[idx] = *reinterpret_cast<char **>(p);
    } else {
        unsigned int size = gFreeListSize[idx];
        *reinterpret_cast<char **>(gMemoryPoolFree) = 0;
        char *base = gMemoryPoolFree;
        gFreeList[idx] = base;
        gMemoryPoolFree += size;
        p = base;
        gFreeList[idx] = *reinterpret_cast<char **>(p);
    }
    return p;
}
void *MemoryPoolManager::NewBlockAux(unsigned int size) {
    // The bucket number occupies the four bytes preceding a newly carved block.
    unsigned int idx = (size >> 4) & 255;
    char *p = gSizeFreeList[idx];
    if (p) {
        gSizeFreeList[idx] = *reinterpret_cast<char **>(p);
    } else {
        *reinterpret_cast<unsigned int *>(gMemoryPoolFree) = idx;
        char *base = gMemoryPoolFree;
        gMemoryPoolFree += ((idx + 1) << 4) + 4;
        p = base + 4;
    }
    return p;
}

void MemoryPoolManager::ResetPoolAux() {
    gMemoryPoolFree = gMemoryPool;
    int i;
    for (i = 255; i >= 0; i--) {
        gSizeFreeList[i] = 0;
    }
    for (i = 25; i >= 0; i--) {
        gFreeList[i] = 0;
    }
}

void MemoryPoolManager::InitAux(unsigned int poolSize) {
    gMemoryPoolSize = poolSize;
    gMemoryPool = (char *)EAGLInternal::EAGLMalloc(poolSize, "EAGLAnim Memory Pool");
    gMaxIdx = 0;
    ResetPool();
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

FnAnimMemoryMap *MemoryPoolManager::NewFnAnimAux(AnimMemoryMap *anim) {
    FnAnimMemoryMap *fnMemMap;
    switch (anim->GetType().GetType()) {
    case AnimTypeId::ANIM_STATELESSQ:
        fnMemMap = reinterpret_cast<FnAnimMemoryMap *>(reinterpret_cast<char *>(anim) - 24);
        break;
    case AnimTypeId::ANIM_STATELESSF3:
        fnMemMap = reinterpret_cast<FnAnimMemoryMap *>(reinterpret_cast<char *>(anim) - 24);
        break;
    case AnimTypeId::ANIM_POSEANIM:
        fnMemMap = reinterpret_cast<FnAnimMemoryMap *>(reinterpret_cast<char *>(anim) - 16);
        break;
    default:
        fnMemMap = static_cast<FnAnimMemoryMap *>(NewFnAnim(anim->GetType().GetType()));
        break;
    }
    fnMemMap->SetAnimMemoryMap(anim);
    return fnMemMap;
}

void MemoryPoolManager::CleanupAux() { EAGLInternal::EAGLFree(gMemoryPool, gMemoryPoolSize); }

void MemoryPoolManager::DeleteBlockByIdxAux(unsigned short idx, void *ptr) {
    *reinterpret_cast<char **>(ptr) = gFreeList[idx];
    gFreeList[idx] = reinterpret_cast<char *>(ptr);
}

void MemoryPoolManager::DeleteBlockAux(void *ptr) {
    unsigned int idx = reinterpret_cast<int *>(ptr)[-1];

    *reinterpret_cast<char **>(ptr) = gSizeFreeList[idx];
    gSizeFreeList[idx] = reinterpret_cast<char *>(ptr);
}

void MemoryPoolManager::DeleteFnAnimAux(FnAnim *fnAnim) {
    if (fnAnim->GetType() == AnimTypeId::ANIM_STATELESSQ) {
        return;
    }
    if (fnAnim->GetType() == AnimTypeId::ANIM_STATELESSF3) {
        return;
    }
    if (fnAnim->GetType() == AnimTypeId::ANIM_POSEANIM) {
        return;
    }
    fnAnim->~FnAnim();
    DeleteBlockByIdx(fnAnim->GetType(), fnAnim);
}
} // namespace EAGLAnim
