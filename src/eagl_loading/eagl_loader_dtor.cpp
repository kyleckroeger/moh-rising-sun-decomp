// AI-assisted GR8E69 reconstruction. See docs/research/loader-resolution.md.
#include "EAGLLoaderMaps.h"
#include "EAGLLoader.h"
#include "EAGLDynamicLoader.h"

namespace EALA {
EAGLLoader::~EAGLLoader() {
    void *data = dynamicLoader->GetElfData();
    delete dynamicLoader;
    dynamicLoader = 0;
    if (ownsData)
        delete (char *)data;

    {
        FilenameMap::iterator it = g_mapByFilename.begin();
        FilenameMap::iterator end = g_mapByFilename.end();
        for (; it != end; ++it) {
            if (it->second == this) {
                g_mapByFilename.erase(it);
                return;
            }
        }
    }
    {
        PointerMap::iterator it = g_mapByPointer.begin();
        PointerMap::iterator end = g_mapByPointer.end();
        for (; it != end; ++it) {
            if (it->second == this) {
                g_mapByPointer.erase(it);
                return;
            }
        }
    }
}
} // namespace EALA
