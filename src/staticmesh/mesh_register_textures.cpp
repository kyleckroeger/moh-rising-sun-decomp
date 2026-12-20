// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#ifdef DECOMP_COMPARE
#include "StaticMesh.h"
#include "Toilet.h"
#include "ToiletExtension.h"
#include "EAGLDynamicLoader.h"
#include <string.h>

extern const char *SHAPE_SYMBOLPREFIX;
extern "C" char *SHAPE_name(void *, int, char *);

void CStaticMesh::RegisterAllTextures() {
    if (m_shapesRegistered)
        return;
    m_pSingleFrameTextures = TLT_LoadFileFromLevelBigFile("single_frame_textures.gsh", 0);
    TLT_FindExtData files;
    if (TLT_FindFirstExtension(files, ".gsh")) {
        char symbol[16];
        strcpy(symbol, SHAPE_SYMBOLPREFIX);
        do {
            char *file = (char *)TLT_LoadFileFromLevelBigFile(files.name, 0);
            SHAPE_name(file, 0, symbol + 6);
            symbol[10] = 0;
            bool found;
            EAGL::DynamicLoader::GetRegisteredVar(symbol, found);
            if (!found)
                EAGL::DynamicLoader::RegisterVar(symbol, file + ((int *)file)[5]);
        } while (TLT_FindNextExtension(files));
    }
    m_shapesRegistered = true;
}
#endif
