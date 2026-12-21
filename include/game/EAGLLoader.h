// AI-assisted reconstruction from GR8E69. See docs/research/loader-resolution.md.
#ifndef GAME_EAGL_LOADER_H
#define GAME_EAGL_LOADER_H
#pragma interface
#include "../game-containers/EALAResource.h"

namespace EAGL { class DynamicLoader; }
namespace EALA {
class EAGLLoader : public Resource {
  public:
    EAGLLoader(void *data, unsigned int size, bool ownsData, void *relocations, const char *shapes);
    virtual ~EAGLLoader();
    static void Shutdown();
    static Pointer<EAGLLoader> LoadFromFile(const char *name, bool flag);
    static Pointer<EAGLLoader> LoadFromMemory(void *data, unsigned int size, const char *name);
    static Pointer<EAGLLoader> LoadFromMemory(void *data, unsigned int size, void *relocations,
                                             const char *shapes);
    EAGL::DynamicLoader *dynamicLoader; // +8
    bool ownsData;                     // +12
};
typedef char EAGLLoaderSizeCheck[sizeof(EAGLLoader) == 16 ? 1 : -1];
} // namespace EALA
#endif
