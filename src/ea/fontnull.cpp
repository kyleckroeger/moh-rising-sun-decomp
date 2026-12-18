// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "FontDriver.h"

static void NULL_draw(FONT*, const FONTCHAR*, float, float) {
}

FONTDRIVER FONTnulldriver = { NULL_draw };
