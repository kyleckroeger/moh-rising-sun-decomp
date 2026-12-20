// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "Screen.h"

// Adapted from kyleckroeger and contributors' CC0 Frontline Screen.cpp.
static inline void ScaleScreen(CMatrix &matrix, const CVector3 &scale) {
    matrix.row[0].x *= scale.x;
    matrix.row[0].y *= scale.y;
    matrix.row[0].z *= scale.z;
    matrix.row[1].x *= scale.x;
    matrix.row[1].y *= scale.y;
    matrix.row[1].z *= scale.z;
    matrix.row[2].x *= scale.x;
    matrix.row[2].y *= scale.y;
    matrix.row[2].z *= scale.z;
    matrix.row[3].x *= scale.x;
    matrix.row[3].y *= scale.y;
    matrix.row[3].z *= scale.z;
}

const CMatrix &CScreen::GetTMViewToScreen() const {
    if (!viewToScreenValid) {
        float depth = -0.03125f * (unsigned int)GetDepthBufferMax();
        CVector3 scale((int)width / 2, -height / 2, depth);
        viewToScreen.BuildTrans(CVector3(0.0f, 0.0f, -1.0f));
        ScaleScreen(viewToScreen, scale);
        viewToScreen.row[3].x = 2048.0f;
        viewToScreen.row[3].y = 2048.0f;
        viewToScreenValid = 1;
    }
    return viewToScreen;
}
