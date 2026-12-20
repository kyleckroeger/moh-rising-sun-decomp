// AI-assisted GR8E69 reconstruction. See docs/research/animation-allocator.md.
#ifndef MOH_ANIMATION_ALLOCATOR_H
#define MOH_ANIMATION_ALLOCATOR_H
#pragma interface
#include "CharacterTask.h"
#include "EAGLAnim/AnimCore.h"

extern "C" void *DWI_alloc(const char *, int, int);
extern "C" void DWI_free(void *);

struct AnimationPool;
typedef EALA::Resource::Pointer<AnimationPool> AnimationPoolPtr;

// ABI names of the Pool methods in the original anonymous namespace.
extern "C" AnimationPoolPtr CreateAnimationPool(unsigned int)
    __asm__("Create__Q256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4PoolUi");
extern "C" void ResetAnimationPool(AnimationPool *)
    __asm__("Reset__Q256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4Pool");
extern "C" void *AllocateAnimationBlock(AnimationPool *, unsigned int)
    __asm__("Alloc__Q256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4PoolUi");
extern "C" bool AnimationPoolContains(const AnimationPool *, void *)
    __asm__("Contains__CQ256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4PoolPv");
extern "C" void FreeAnimationBlock(AnimationPool *, void *)
    __asm__("Free__Q256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4PoolPv");

namespace EAGLAnim {
class Initializer {
  public:
    static void InitInternal(unsigned int, bool);
};
} // namespace EAGLAnim

namespace EALA {
namespace Character {

class Animation::Allocator : public EAGLAnim::MemoryPoolManager {
  public:
    Allocator();
    virtual ~Allocator();
    virtual void InitAux(unsigned int);
    virtual void CleanupAux();
    virtual unsigned int GetMemoryPoolUsageAux();
    virtual unsigned int GetFreePoolSizeAux();
    virtual void *NewBlockAux(unsigned int size);
    virtual void DeleteBlockAux(void *ptr);
    virtual void *NewBlockByIdxAux(unsigned short index);
    virtual void DeleteBlockByIdxAux(unsigned short index, void *ptr);
    virtual void ResetPoolAux();
    void Reset();

    AnimationPoolPtr primary;
    AnimationPoolPtr secondary;
    int overflow;
    int resetting;
};

extern Animation::Allocator *g_pAllocator
    __asm__("_56_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa.g_pAllocator");

} // namespace Character
} // namespace EALA
#endif
