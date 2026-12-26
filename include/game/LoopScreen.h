#ifndef GAME_LOOP_SCREEN_H
#define GAME_LOOP_SCREEN_H
#pragma interface
// AI-assisted runtime view, bounded by g_screen. See docs/Rendering.md.
#include "Screen.h"
namespace EAGL { class Device; class RenderContext; class DynamicLoader; }
#ifdef GAME_WHOLE_FILE
#include "Camera.h"
#include "LoopViewport.h"
#else
class CCamera;
class CViewport;
#endif
class CScreenEAGL : public CScreen {
  public:
    CScreenEAGL(EScreenWidth, EFrameFormat, EDepthFormat);
    virtual ~CScreenEAGL();
    void Shutdown();
    void SetClear(bool);
    CScreen *SetCurrent();
    static void MemInit();
    CDrawContext *GetOrthographicDrawContext() const;
    int Wait();
    virtual CDrawContext *NewDrawContext(const CCamera &, const CViewport &) const;
    virtual void DeleteDrawContext(CDrawContext *) const;

    unsigned char unknown68[8];
    EAGL::Device *device;           // +0x70
    EAGL::RenderContext *context;   // +0x74
    EAGL::DynamicLoader *loader;    // +0x78
    unsigned char unknown7c[4];
#ifdef GAME_WHOLE_FILE
    CCamera camera __attribute__((aligned(16))); // +0x80
    CViewport viewport;             // +0x340
#else
    unsigned char cameraStorage[0x2c0] __attribute__((aligned(16))); // +0x80, a CCamera, bounded by the following viewport
    unsigned char viewportStorage[0x70]; // +0x340
#endif
    CDrawContext *orthographic;     // +0x3b0
    int field3b4, field3b8;
    unsigned char unknown3bc[4];
};
typedef char ScreenEaglSizeCheck[sizeof(CScreenEAGL) == 960 ? 1 : -1];
extern CScreenEAGL g_screen;
#endif
