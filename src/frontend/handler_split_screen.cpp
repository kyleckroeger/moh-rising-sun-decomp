// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "PackageHandlers.h"

HandlerSplitScreen::~HandlerSplitScreen() {
    engine->QueueMessage(FEHashUpper("Split Screen Close"), 0, 0, (FEObject *)-2, 0);
}
