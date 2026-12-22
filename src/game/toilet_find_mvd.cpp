// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"

bool TLT_IsFileInMVDRepository(char *file) {
    return g_toilet.mvdFiles.Find(file) != g_toilet.mvdFiles.End();
}
