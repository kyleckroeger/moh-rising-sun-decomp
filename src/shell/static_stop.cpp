// AI-assisted reconstruction from GR8E69. Part of the original StaticScreen.cpp. StopLoading frees the
// two loading-screen sprites.
#include "CameraShake.h"
#include "StaticScreen.h"

void CStaticScreen::StopLoading() {
    if (progressBar) {
        delete progressBar;
        progressBar = 0;
    }
    if (icon) {
        delete icon;
        icon = 0;
    }
}
