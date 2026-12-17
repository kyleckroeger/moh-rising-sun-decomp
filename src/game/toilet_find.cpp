// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"

#if defined(DECOMP_COMPARE)
bool TLT_IsFileInRepository(char *file) {
    return g_toilet.levelFiles.Find(file) != g_toilet.levelFiles.End();
}
#endif
