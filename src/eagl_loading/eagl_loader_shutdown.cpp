// AI-assisted GR8E69 reconstruction. See docs/research/loader-resolution.md.
#include "EAGLLoaderMaps.h"
#include "EAGLLoader.h"

void EALA::EAGLLoader::Shutdown() {
    g_mapByFilename.clear();
    g_mapByPointer.clear();
}
