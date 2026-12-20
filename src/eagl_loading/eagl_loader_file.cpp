// AI-assisted reconstruction from GR8E69. See docs/research/loader-resolution.md.
#include "EAGLLoaderMaps.h"
#include "EAGLLoader.h"

extern "C" void *DWI_alloc(const char *, int, int);
inline void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }

void *TLT_LoadFileFromLevelBigFile(const char *, int *);
void *TLT_LoadFileNormal(const char *, int *, int);

namespace EALA {
Resource::Pointer<EAGLLoader> EAGLLoader::LoadFromFile(const char *name, bool inLevel) {
    if (inLevel) {
        int size;
        void *data = TLT_LoadFileFromLevelBigFile(name, &size);
        if (data) {
            PointerMap::iterator found = g_mapByPointer.find(data);
            if (found != g_mapByPointer.end())
                return found->second;
            EAGLLoader *loader = new ("source/system/EAGLLoader.cpp:844")
                EAGLLoader(data, size, false, 0, 0);
            if (loader) {
                g_mapByPointer[data] = loader;
                return loader;
            }
        }
    } else {
        FilenameMap::iterator found = g_mapByFilename.find(name);
        if (found != g_mapByFilename.end())
            return found->second;
        int size;
        void *data = TLT_LoadFileNormal(name, &size, 0);
        if (data) {
            EAGLLoader *loader = new ("source/system/EAGLLoader.cpp:886")
                EAGLLoader(data, size, true, 0, 0);
            if (loader) {
                g_mapByFilename[name] = loader;
                return loader;
            }
        }
    }
    return 0;
}
} // namespace EALA
