// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "PackageHandlers.h"

void HandlerSplitScreen::GotoNextScreen() {
    engine->QueuePackageSwitch("MPGameOptions.fng", package);
}
