#include "DrawContextQueues.h"

void CDrawContextEAGL::BeginDraw(bool clear) {
    CMatrix viewMatrix;
    CMatrix *view = &viewMatrix;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    const CMatrix &worldToCamera = camera->worldToCamera;
    view->BuildScale(CVector3(1.0f, 1.0f, -1.0f));
    CMatrix::s_TempMat = *view;
    view->Multiply(worldToCamera, CMatrix::s_TempMat);
    viewPort->SetViewMatrix(*(const MATRIX4 *)view);
    if (viewport->dirty || ScreenshotIsActive() || appliedViewport != viewport) {
        appliedViewport = viewport;
        float top = viewport->top;
        float left = viewport->left;
        float height = viewport->bottom - top;
        float width = viewport->right - left;
        viewPort->SetShape(left, top, width, height, 0.0f, 1.0f);
        viewport->dirty = 0;
    }
    if (camera->field_160) {
        if (camera->perspective) {
            EAGL::ViewPort *port = viewPort;
            float fov = camera->GetHFOV() * 57.295776f;
            float aspect = camera->GetHFOV() / camera->GetVFOV();
            port->SetPerspective(fov, aspect, camera->nearClip, camera->farClip);
        } else {
            viewPort->SetOrthographicScreenSpace(camera->nearClip, camera->farClip);
        }
        camera->field_160 = 0;
    }
    viewPort->BeginView();
    if (ScreenshotIsActive()) {
        float x, y;
        GetScreenshotViewportOffsets(&x, &y);
        float vp[6];
        GXGetViewportv(vp);
        vp[0] += x;
        vp[1] += y;
        GXSetViewport(vp[0], vp[1], vp[2], vp[3], vp[4], vp[5]);
    }
    if (clear) {
        int flags = 2;
        g_screen.renderContext->SetZWritesEnable(true);
        if (screen->GetClear())
            flags = 3;
        viewPort->ClearViewPort((EAGL::ClearFlags)flags);
    }
}

void CDrawContextEAGL::EndDraw() {
    viewPort->EndView();
}

