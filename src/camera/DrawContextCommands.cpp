#include "DrawContextQueues.h"

void CDrawContext::InitCommands() {
    for (int i = 0; i <= 12; i++) {
        while (bins[i].size())
            bins[i].pop();
    }
}

static inline void LoadSlot(CMatrix &matrix) {
    matrix.GetSlot(0);
}

void CDrawContext::AddCommand(ERenderBins bin, const DrawCommand &command) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    DrawCommandData data;
    data.field_40 = command;
    if (modelView)
        data.field_00 = *modelView;
    else
        LoadSlot(data.field_00);
    bins[bin].push(data);
}

void CDrawContext::ExecCommands() {
    CMatrix *previous = modelView;
    for (int i = 0; i <= 12; i++) {
        int bin = i;
        if (b_ReverseParticleVsTranslucentSorting) {
            if (i == 8)
                bin = 9;
            else if (i == 9)
                bin = 8;
        }
        while (!bins[bin].empty()) {
            const DrawCommandData &command = bins[bin].top();
            modelView = (CMatrix *)&command.field_00;
            command.field_40.function(this, (void *)&command.field_40.arguments);
            bins[bin].pop();
        }
    }
    modelView = previous;
}

CDrawContextEAGL::CDrawContextEAGL(const CCamera &camera, const CViewport &viewport, const CScreen &screen, EAGL::ViewPort *viewPort, float value)
    : CDrawContext(camera, viewport, screen) {
    unknown230 = value;
    this->viewPort = viewPort;
}

