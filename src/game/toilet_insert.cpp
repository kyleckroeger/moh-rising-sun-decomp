// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"

void TLT_InsertFileInRepository(char *file) {
    g_toilet.levelFiles.Insert(file, file);
}
