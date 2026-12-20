// AI-assisted GR8E69 reconstruction. See docs/research/static-mesh-init.md.
#include "profile.h"
#include "StaticMeshShapes.h"

#include "Toilet.h"
#include "ToiletExtension.h"
#include "EAGLDynamicLoader.h"
#include <string.h>

extern const char *SHAPE_SYMBOLPREFIX;
extern "C" char *SHAPE_name(void *, int, char *);

void CStaticMesh::InitAnimatedTexturesOnly() {
    MeshShapeMap::iterator it = g_animShapesMap.find(mesh);
    if (it != g_animShapesMap.end()) {
        animShapes = (AnimShapeList *)&it->second;
    }
}
static inline void LoadSingleFrameTextures(void *&textures) {
    textures = TLT_LoadFileFromLevelBigFile("single_frame_textures.gsh", 0);
}

static inline char *LoadShapeFile(TLT_FindExtData &f) {
    return (char *)TLT_LoadFileFromLevelBigFile(f.name, 0);
}
static inline bool NextShapeFile(TLT_FindExtData &f) {
    return TLT_FindNextExtension(f);
}
static inline bool FirstShapeFile(TLT_FindExtData &f) {
    return TLT_FindFirstExtension(f, ".gsh");
}
void CStaticMesh::RegisterAllTextures() {
    if (m_shapesRegistered) {
        return;
    }
    LoadSingleFrameTextures(m_pSingleFrameTextures);
    TLT_FindExtData files;
    bool foundFile = FirstShapeFile(files);
    if (foundFile) {
        char symbol[16];
        strcpy(symbol, SHAPE_SYMBOLPREFIX);
        while (foundFile) {
            char *file = LoadShapeFile(files);
            SHAPE_name(file, 0, symbol + 6);
            symbol[10] = 0;
            bool found;
            EAGL::DynamicLoader::GetRegisteredVar(symbol, found);
            if (!found) {
                EAGL::DynamicLoader::RegisterVar(symbol, file + ((int *)file)[5]);
            }
            foundFile = NextShapeFile(files);
        }
    }
    m_shapesRegistered = true;
}

void CStaticMesh::UnRegisterAllTextures() {
    g_animShapesMap.clear();
    TLT_FindExtData files;
    bool foundFile = FirstShapeFile(files);
    if (foundFile) {
        char symbol[16];
        strcpy(symbol, SHAPE_SYMBOLPREFIX);
        while (foundFile) {
            char *file = LoadShapeFile(files);
            SHAPE_name(file, 0, symbol + 6);
            symbol[10] = 0;
            bool found;
            EAGL::DynamicLoader::GetRegisteredVar(symbol, found);
            if (found) {
                EAGL::DynamicLoader::UnRegisterVar(symbol);
            }
            foundFile = NextShapeFile(files);
        }
    }
    m_pSingleFrameTextures = 0;
    m_shapesRegistered = false;
}
