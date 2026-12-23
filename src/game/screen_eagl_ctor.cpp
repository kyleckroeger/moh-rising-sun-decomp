// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "ScreenConstruction.h"

CScreenEAGL::CScreenEAGL(EScreenWidth w, EFrameFormat frame, EDepthFormat depth)
    : CScreen(w, 448, frame, depth), device(0), context(0), loader(0), viewport(0, 0, w, 448) {
    orthographic = 0;
    field3b4 = 0;
    field3b8 = 0;
}
