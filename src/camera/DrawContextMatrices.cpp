// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "profile.h"
#include <vector>
#include "AlgorithmTypes.h"
#include "Camera.h"
#include "Screen.h"
#include "MatrixProduct.h"

class CViewport {
public:
    const CMatrix &GetTMClipToView() const;
};

struct DrawCommandQueue {
    _STL::vector<DrawCommandData> c;
    _STL::less<DrawCommandData> comp;
};

// Local view of the three matrix initialization checks. The optional
// identity flag follows kyleckroeger and contributors' Frontline CMatrix.h
// (0c72cd69, CC0 1.0). Only the default path is used in this fragment.
struct ContextMatrix : CMatrix {
    ContextMatrix(int identity = 0) {
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        if (identity)
            GetSlot(0);
    }
};

// The four components at +0xe0 start at one.
struct ContextFactors {
    float x, y, z, w;
    ContextFactors(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
};

class CFog;
class CDrawContext {
public:
    CDrawContext(const CCamera &, const CViewport &, const CScreen &);
    void SetCamera(CCamera &);
    void SetViewport(CViewport &);
    virtual ~CDrawContext();
    virtual void BeginDraw(bool) = 0;
    virtual void EndDraw() = 0;
    virtual void ClearZBuffer() = 0;
    virtual bool IsSphereInView(const CVector3 &, float) = 0;

    ContextMatrix worldToClip;
    ContextMatrix clipToScreen;
    ContextMatrix worldToScreen;
    const CMatrix *modelView;
    const CMatrix *worldToCamera;
    const CMatrix *cameraToClip;
    const CMatrix *clipToView;
    const CMatrix *viewToScreen;
    const CCamera *camera;
    CFog *fog;
    unsigned char unknown_dc[4];
    ContextFactors field_e0;
    void *visibleList0;
    void *visibleList1; // The original constructor leaves the middle pointer untouched.
    void *visibleList2;
    int field_fc;
    unsigned char unknown_100[20];
    const CViewport *viewport;
    const CViewport *appliedViewport;
    const CScreen *screen;
    DrawCommandQueue bins[13];
};

CDrawContext::CDrawContext(const CCamera &cam, const CViewport &vp, const CScreen &scr)
    : modelView(0), worldToCamera(&cam.worldToCamera), cameraToClip(&cam.cameraToClip),
      clipToView(&vp.GetTMClipToView()), viewToScreen(&scr.GetTMViewToScreen()),
      camera(&cam), fog(0), field_e0(1, 1, 1, 1), viewport(&vp), appliedViewport(0),
      screen(&scr), visibleList0(0), visibleList2(0), field_fc(0) {
    MultiplyRows(worldToClip.row, *worldToCamera, *cameraToClip);
    MultiplyRows(clipToScreen.row, *clipToView, *viewToScreen);
    MultiplyRows(worldToScreen.row, worldToClip, clipToScreen);
}

void CDrawContext::SetCamera(CCamera &next) {
    camera = &next;
    worldToCamera = &next.worldToCamera;
    cameraToClip = &next.cameraToClip;
    MultiplyRows(worldToClip.row, *worldToCamera, *cameraToClip);
}

void CDrawContext::SetViewport(CViewport &next) {
    viewport = &next;
    clipToView = &next.GetTMClipToView();
    MultiplyRows(clipToScreen.row, *clipToView, *viewToScreen);
    MultiplyRows(worldToScreen.row, worldToClip, clipToScreen);
}
