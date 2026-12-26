// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EAGLAnim/Initializer.h"
#include "EAGLAnim/AnimBank.h"
#include "EAGLDynamicLoader.h"

namespace EAGLAnim {
// Only the single byte allocation and factory pointer assignment are established.
class FnAnimFactory {
  public:
    static FnAnimFactory *mpFactory;
    static void *operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
};

void Initializer::InitInternal(unsigned int poolSize, bool) {
    MemoryPoolManager::gDefaultMemoryManager = new MemoryPoolManager;
    if (!MemoryPoolManager::gMemoryManager)
        MemoryPoolManager::gMemoryManager = MemoryPoolManager::gDefaultMemoryManager;
    MemoryPoolManager::gMemoryManager->InitAux(poolSize);
    FnAnimFactory::mpFactory = new FnAnimFactory;
    EAGL::DynamicLoader::gConsPool.AddType(EAGL::DynamicLoader::AnimBankType, AnimBank::Constructor, AnimBank::Destructor);
}
} // namespace EAGLAnim
