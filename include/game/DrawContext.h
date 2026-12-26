#ifndef DRAWCONTEXT_H
#define DRAWCONTEXT_H
// A scoped view of the draw context. The two matrix pointers are named from how the sky box
// uses them.
#include "CMatrix.h"

enum ERenderBins { RenderBinUnknown = 0 };

class CDrawContext;
// One queued draw: the bins run their commands in key order, calling execute with the address of the parameters. The
// member names are inferred.
struct DrawCommand {
    unsigned int sortKey;
    unsigned int secondKey; // +0x04, decides between equal keys
    unsigned int unknown_08;
    void *parameters[4]; // +0x0c, handed to the execute function
    void (*execute)(CDrawContext &, void **);
};
struct COORD3;

class CCamera;
class CFog;
// The context's binding; its owner is compared with the player's view word before a player's weapon is drawn.
struct DrawBinding {
    unsigned char unknown_0[0x18];
    int owner;
};
class CDrawContext {
public:
    unsigned char unknown000[192];
    CMatrix *modelView;
    CMatrix *camera;
    unsigned char unknown0c8[212 - 200];
    CCamera *sceneCamera; // +0xd4
    CFog *fog;            // +0xd8
    unsigned char unknown0dc[240 - 220];
    void *visibleLists[3]; // +0xf0: the scene's vectors filled before a draw
    unsigned char unknown0fc[4];
    unsigned int clipFlags; // +0x100, cleared by CVolBox::TestVisibility
    float screenLow[2];  // +0x104, projected bounds from volume visibility
    float screenHigh[2]; // +0x10c
    DrawBinding *binding; // +0x114
    unsigned char unknown118[548 - 280];
    void SetCamera(CCamera &);
    void SetViewport(class CViewport &);
    void AddCommand(ERenderBins bin, const DrawCommand &command);
    bool GetFogValue(float distance, float &value);
    void InitCommands();
    void ExecCommands();
    // The table pointer follows the fields, at +0x224. The table holds the destructor and four
    // pure virtual slots. Only the last slot's use is observed, by CStaticMesh::IsVisible, and its
    // name is inferred from that use.
    virtual ~CDrawContext();
    // Bracket a draw: slot names inferred from CStaticScreen::DrawLoadingText.
    virtual void Begin(int) = 0;
    virtual void End() = 0;
    virtual void ClearZBuffer() = 0;
    virtual int IsSphereVisible(const COORD3 &center, float radius) = 0;
    static int b_ReverseParticleVsTranslucentSorting;
};

#endif
