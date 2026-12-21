// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#ifdef DECOMP_COMPARE
#include "LoopScreen.h"
#include "CameraInit.h"

struct ScreenViewportView {
    float left, top, right, bottom, width, height;
    int view;
    int unknown1c;
    CMatrix clipToView;
    int valid;
    int field64;
};

CScreenEAGL::CScreenEAGL(EScreenWidth w, EFrameFormat frame, EDepthFormat depth)
    : CScreen(w, 448, frame, depth), device(0), context(0), loader(0) {
    InitCamera(*(CCamera *)cameraStorage);
    ScreenViewportView &vp = *(ScreenViewportView *)viewportStorage;
    float viewWidth = w;
    vp.left = 0;
    vp.top = 0;
    vp.width = viewWidth;
    vp.height = 448.0f;
    vp.right = viewWidth;
    vp.bottom = 448.0f;
    vp.view = 0;
    InitMatrix();
    vp.valid = 0;
    vp.field64 = 1;
    orthographic = 0;
    field3b4 = 0;
    field3b8 = 0;
}
#endif
