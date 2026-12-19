#ifndef VIDEODRIVER_H
#define VIDEODRIVER_H
// RCMP's video driver and its hardware implementation. Class and method names come from the
// original symbols. Member names follow what the code does with them.
#include "VideoDriverBase.h"

struct tBigYUVSwizzler;
struct _GXRenderModeObj;

class GCHW_VD : public RCMP::VIDEO_DRIVER {
public:
    GCHW_VD(RCMP::DECODER *, RCMP::FRAME *, _GXRenderModeObj *);
    virtual ~GCHW_VD();
    static void *operator new(unsigned int);
    static void operator delete(void *p) { RCMP::rcmp_sys.release(p); }
    virtual void SetPosition(float x, float y, float z);
    virtual void SetScale(float x, float y);
    virtual void Draw(RCMP::FRAME *frame);
    virtual void ReDraw();
    virtual void CompleteDraw();
    void iDraw();

    tBigYUVSwizzler *swizzler;
    unsigned char textures[96];
    RCMP::FRAME *frame;
    float width;
    float height;
    float z;
    float x;
    float y;
    float right;
    float bottom;
    float scaleX;
    float scaleY;
    _GXRenderModeObj *renderMode; // +0x94
};

#endif
