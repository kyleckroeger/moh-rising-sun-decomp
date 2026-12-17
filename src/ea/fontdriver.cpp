// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "FontDriver.h"

extern "C" {
void MEM_copy(void*, const void*, int);

void FONT_installdriver(FONTDRIVER* driver) {
    FONTcurrentdriver = driver;
}

void FONT_installdriverextensions(FONTDRIVEREXT* extensions) {
    MEM_copy(&FONTcurrentdriverext, extensions, extensions->size);
}
}
