// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "LoopScreen.h"
#include "Camera.h"

CScreenEAGL::~CScreenEAGL() {
    Shutdown();
    ((CCamera *)cameraStorage)->CCamera::~CCamera();
}
