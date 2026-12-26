// AI-assisted reconstruction of the decal manager's draw submission; see docs/Rendering.md.
#include "DecalManager.h"
#include "DrawContext.h"
int CDecalManager::IsVisible(CDrawContext &) const { return 1; }
unsigned int CDecalManager::IsDrawEnabled() const { return 1; }
void CDecalManager::Draw(CDrawContext &context) {
    DrawCommand command;
    command.parameters[0] = this;
    command.execute = ExecuteDraw;
    context.AddCommand((ERenderBins)7, command);
}
