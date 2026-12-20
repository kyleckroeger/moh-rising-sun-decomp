// AI-assisted GR8E69 reconstruction. See docs/research/animation-allocator.md.
#include "profile.h"
#include "AnimationPool.h"

extern "C" void *MEM_allocalign(const char *, int, int, int, int);
extern "C" void MEM_free(void *);

extern const char animationPoolVtable[] __asm__("_vt.Q256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4Pool");
extern const char resourceVtable[] __asm__("_vt.Q24EALA8Resource");
extern "C" AnimationPool *ConstructAnimationPool(AnimationPool *, unsigned int)
    __asm__("__Q256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4PoolUi");
extern "C" void DestroyAnimationPool(AnimationPool *, int)
    __asm__("_._Q256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4Pool");

AnimationPoolPtr CreateAnimationPool(unsigned int bytes) {
    AnimationPool *pool = (AnimationPool *)DWI_alloc("source/Character/AnimationAllocator.cpp:148",
                                                     sizeof(AnimationPool), 1024);
    return ConstructAnimationPool(pool, bytes);
}

AnimationPool *ConstructAnimationPool(AnimationPool *pool, unsigned int bytes) {
    static const char name[] = "Animation Memory Pool";
    pool->references = 0;
    pool->vtable = animationPoolVtable;
    pool->unknown_14 = 0;
    pool->unknown_18 = 0;
    pool->unknown_1c = 0;
    pool->requested = bytes;
    pool->unknown_24 = 0;
    pool->start = (char *)MEM_allocalign(name, bytes, 64, 16, 0);
    pool->capacity = bytes;
    ResetAnimationPool(pool);
    pool->generation = 0;
    return pool;
}

void DestroyAnimationPool(AnimationPool *pool, int mode) {
    pool->vtable = animationPoolVtable;
    MEM_free(pool->start);
    pool->vtable = resourceVtable;
    if (mode & 1)
        ::operator delete(pool);
}
