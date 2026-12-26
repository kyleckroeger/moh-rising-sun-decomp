// The pool that every animation function and its buffers come from. See docs/Animation.md.
#ifndef MOH_EAGLANIM_MEMORYPOOLMANAGER_H
#define MOH_EAGLANIM_MEMORYPOOLMANAGER_H
#include "AnimCore.h"

namespace EAGLAnim {
// Original symbols: _Q28EAGLAnim17MemoryPoolManager.gMemoryManager (0x802d2e5c)
// and the *Aux virtual methods. Slot order verified from _vt.Q28EAGLAnim17MemoryPoolManager.
// FnDeltaF1 calls NewBlockAux (slot +48) and DeleteBlockAux (slot +56) through gMemoryManager.
class MemoryPoolManager {
  public:
#include "AnimAllocation.h"
    virtual ~MemoryPoolManager();
    virtual void InitAux(unsigned int poolSize);
    virtual void CleanupAux();
    virtual unsigned int GetMemoryPoolUsageAux();
    virtual unsigned int GetFreePoolSizeAux();
    virtual void *NewBlockAux(unsigned int size);
    virtual void DeleteBlockAux(void *ptr);
    virtual void *NewBlockByIdxAux(unsigned short idx);
    virtual void DeleteBlockByIdxAux(unsigned short idx, void *ptr);
    virtual FnAnim *NewFnAnimAux(AnimTypeId::Type type);
    virtual FnAnimMemoryMap *NewFnAnimAux(AnimMemoryMap *anim);
    virtual void DeleteFnAnimAux(FnAnim *fnAnim);
    virtual void InitAnimMemoryMapAux(AnimMemoryMap *memMap);
    virtual void ResetPoolAux();

    static FnAnim *NewFnAnim(AnimTypeId::Type t) { return gMemoryManager->NewFnAnimAux(t); }
    static void *NewBlockByIdx(unsigned short idx) { return gMemoryManager->NewBlockByIdxAux(idx); }
    static unsigned int GetMemoryPoolUsage() { return gMemoryManager->GetMemoryPoolUsageAux(); }
    static void ResetPool() { gMemoryManager->ResetPoolAux(); }
    static void DeleteBlockByIdx(unsigned short idx, void *p) { gMemoryManager->DeleteBlockByIdxAux(idx, p); }
    static void *NewBlock(unsigned int size) { return gMemoryManager->NewBlockAux(size); }
    static void DeleteBlock(void *p) { gMemoryManager->DeleteBlockAux(p); }
    static FnAnimMemoryMap *NewFnAnim(AnimMemoryMap *a) { return gMemoryManager->NewFnAnimAux(a); }
    static void DeleteFnAnim(FnAnim *a) { gMemoryManager->DeleteFnAnimAux(a); }
    static void InitAnimMemoryMap(AnimMemoryMap *a) { gMemoryManager->InitAnimMemoryMapAux(a); }

  protected:
    static MemoryPoolManager *gMemoryManager;
    static MemoryPoolManager *gDefaultMemoryManager;
    friend class Initializer;
    static void *operator new(unsigned int n) { return EAGLInternal::EAGLMalloc(n, 0); }
    static char *gMemoryPool;
    static char *gMemoryPoolFree;
    static unsigned int gMemoryPoolSize;
    static unsigned short gMaxIdx;
    static unsigned short gFreeListSize[25];
    static char *gFreeList[26];
    static char *gSizeFreeList[256];
};
} // namespace EAGLAnim

#endif
