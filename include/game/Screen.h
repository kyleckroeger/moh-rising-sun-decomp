#ifndef SCREEN_H
#define SCREEN_H
#pragma interface
// A scoped view of CScreen. Method names come from the original symbols; the compiler
// places the table pointer at +100, after these members.
#include "CMatrix.h"
#include "Color.h"
// Parameter names are preserved by the constructor symbol. Values remain unidentified.
enum EScreenWidth {};
enum EFrameFormat {};
enum EDepthFormat {};

class CCamera;
class CViewport;
class CDrawContext;
class CScreen {
public:
    CScreen(EScreenWidth, int, EFrameFormat, EDepthFormat);
    void SetupSafeArea();
    static void Init();
    static int GetVSyncs();
    int GetDepthBufferMax() const;
    // Table order, from the original table; the platform implementation identifies the pure slots.
    virtual ~CScreen();
    virtual CScreen *SetCurrent();
    virtual void Shutdown() = 0;
    virtual int Flip();
    virtual int Wait();
    virtual void SetClear(bool clear);
    virtual void SetClearColor(const CColor &color);
    virtual bool GetClear() const;
    virtual const CColor &GetClearColor() const;
    virtual const CMatrix &GetTMViewToScreen() const;
    virtual CDrawContext *GetOrthographicDrawContext() const = 0;
    virtual CDrawContext *NewDrawContext(const CCamera &, const CViewport &) const = 0;
    virtual void DeleteDrawContext(CDrawContext *) const = 0;
    virtual void Clear();
    virtual int CaptureCB();

    bool clear;
    CColor clearColor;
    int field08;
    unsigned int width; // +0x0c
    int height;         // +0x10
    EFrameFormat frameFormat;
    int depthFormat;
    unsigned char unknown1c[4];
    mutable CMatrix viewToScreen;    // +0x20
    mutable int viewToScreenValid;   // +0x60

    static void ResetTimer();
    static float m_sTickValue;
    static float m_sTickPerSecond;
    static CScreen *m_spScreen;
    static unsigned int m_sWidth;
    static int m_sHeight;
    static int m_sVideoMode;
    static float m_sWidthScale;
    static float m_sHeightScale;
    static float m_2dXScale;
    static float m_2dYScale;
    static float m_2dXDisp;
    static float m_2dYDisp;
    static volatile int m_sFrameNum;
};
// In Screen.cpp.
void WaitScreen();
#endif
