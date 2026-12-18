// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "FontDriver.h"

extern "C" {
void* FONT_create(void* font) {
    if (FONTcurrentdriver->create)
        FONTcurrentdriver->create(font);
    return font;
}

void FONT_destroy(void* font) {
    if (FONTcurrentdriver->destroy)
        FONTcurrentdriver->destroy(font);
}
}
