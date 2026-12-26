#ifndef DRAWCONTEXT_H
#define DRAWCONTEXT_H
// The state of one view's drawing: the camera's and screen's matrices with their products, the current object's transform
// and the queued draws. Class, method and static names come from the symbols; member names are inferred, several from
// Frontline's class. See docs/Rendering.md.
#include "CMatrix.h"
#include "DrawCommand.h"
#include "DrawCommandQueue.h"

class CCamera;
class CFog;
class CScreen;
class CViewport;
class CDrawContext {
  public:
    CDrawContext(const CCamera &, const CViewport &, const CScreen &);
    void SetCamera(CCamera &);
    void SetViewport(CViewport &);
    void AddCommand(ERenderBins bin, const DrawCommand &command);
    bool GetFogValue(float distance, float &value);
    void InitCommands();
    void ExecCommands();

    CMatrix worldToClip;
    CMatrix clipToScreen;
    CMatrix worldToScreen;
    CMatrix *modelView;           // +0xc0
    const CMatrix *worldToCamera; // +0xc4
    const CMatrix *cameraToClip;
    const CMatrix *clipToView;
    const CMatrix *viewToScreen;
    CCamera *camera; // +0xd4
    CFog *fog;       // +0xd8
    unsigned char unknown0dc[4];
    CVector3 scale;         // +0xe0; set to one, use not observed. Name from Frontline.
    void *lights;           // +0xf0: the scene's lists of visible lights, shadows and projectors, filled before a draw.
    void *shadows;
    void *projectors;       // +0xf8
    int drawArgument;       // +0xfc: a thrown bullet passes its argument to its model's draw here.
    unsigned int clipFlags; // +0x100, cleared by CVolBox::TestVisibility
    float screenLow[2];     // +0x104, projected bounds from volume visibility
    float screenHigh[2];    // +0x10c
    CViewport *viewport;    // +0x114
    CViewport *appliedViewport; // The one last handed to the EAGL viewport.
    const CScreen *screen;
    DrawCommandQueue bins[13]; // +0x120; one priority queue per render bin.
    // The table pointer follows the fields, at +0x224.
    virtual ~CDrawContext() {}
    virtual void BeginDraw(bool clear) = 0;
    virtual void EndDraw() = 0;
    virtual void ClearZBuffer() = 0;
    virtual bool IsSphereInView(const CVector3 &center, float radius) = 0;
    static int b_ReverseParticleVsTranslucentSorting;
};
typedef char DrawContextBaseSizeCheck[sizeof(CDrawContext) == 0x228 ? 1 : -1];

#endif
