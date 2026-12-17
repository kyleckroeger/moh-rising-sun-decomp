// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"

#if defined(DECOMP_COMPARE)
bool TLT_IsFileInMVDRepository(char *file) {
    return g_toilet.mvdFiles.Find(file) != g_toilet.mvdFiles.End();
}
#endif
