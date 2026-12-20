// AI-assisted reconstruction from GR8E69. See docs/research/loader-resolution.md.
#include "EAGLLoaderMaps.h"
#include "EAGLLoader.h"

extern "C" void *DWI_alloc(const char *, int, int);
inline void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }

namespace EALA {
Resource::Pointer<EAGLLoader> EAGLLoader::LoadFromMemory(void *data, unsigned int size, const char *name) {
    PointerMap::iterator found = g_mapByPointer.find(data);
    if (found != g_mapByPointer.end())
        return found->second;
    EAGLLoader *loader = new ("source/system/EAGLLoader.cpp:919")
        EAGLLoader(data, size, false, 0, name);
    if (loader) {
        g_mapByPointer[data] = loader;
        return loader;
    }
    return 0;
}

Resource::Pointer<EAGLLoader> EAGLLoader::LoadFromMemory(void *data, unsigned int size,
                                                       void *relocations, const char *shapes) {
    PointerMap::iterator found = g_mapByPointer.find(data);
    if (found != g_mapByPointer.end())
        return found->second;
    EAGLLoader *loader = new ("source/system/EAGLLoader.cpp:950")
        EAGLLoader(data, size, false, relocations, shapes);
    if (loader) {
        g_mapByPointer[data] = loader;
        return loader;
    }
    return 0;
}
} // namespace EALA
