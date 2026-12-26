// A fragment of the original glare code: CGlare's static calls. Names come from the symbol table.
#include "GlareManager.h"

void CGlare::InitClass() { g_manager.Init(); }

void CGlare::ResetClass() { g_manager.Reset(); }

void CGlare::ShutdownClass() { g_manager.Shutdown(); }

CGlare *CGlare::Create(int id, bool add) {
    CGlare *glare = g_manager.Create(id);
    if (add && glare)
        g_scene.Add(*glare, 0);
    return glare;
}

void CGlare::Draw(CDrawContext &context) {
    DrawCommand command;
    command.parameters[0] = this;
    command.execute = CGlareManager::ExecuteDraw;
    context.AddCommand((ERenderBins)10, command);
}
