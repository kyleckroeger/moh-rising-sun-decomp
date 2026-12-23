// AI-assisted GR8E69 constructor view of the platform screen. See docs/Rendering.md.
// LoopScreen.h is the view for ordinary use; here the camera and viewport are real members.
#ifndef GAME_SCREEN_CONSTRUCTION_H
#define GAME_SCREEN_CONSTRUCTION_H
#pragma interface
#define SCENE_NODE_MEMBERS // Must precede the first include of SceneNode.h.
#include "CameraConstruction.h"
#include "Screen.h"
#include "ViewportConstruction.h"
namespace EAGL { class Device; class RenderContext; class DynamicLoader; }

class CScreenEAGL : public CScreen {
  public:
    CScreenEAGL(EScreenWidth, EFrameFormat, EDepthFormat);
    virtual ~CScreenEAGL();
    unsigned char unknown68[8];
    EAGL::Device *device;           // +0x70
    EAGL::RenderContext *context;   // +0x74
    EAGL::DynamicLoader *loader;    // +0x78
    unsigned char unknown7c[4];
    CCamera camera;                 // +0x80
    unsigned char unknown334[0x2c0 - sizeof(CCamera)];
    ViewportConstruction viewport;    // +0x340
    CDrawContext *orthographic;     // +0x3b0
    int field3b4, field3b8;
    unsigned char unknown3bc[4];
};
typedef char ScreenEaglConstructionSizeCheck[sizeof(CScreenEAGL) == 960 ? 1 : -1];
#endif
