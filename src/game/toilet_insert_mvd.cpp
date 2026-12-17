// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"

void TLT_InsertFileInMVDRepository(char *file) {
    g_toilet.mvdFiles.Insert(file, file);
}
