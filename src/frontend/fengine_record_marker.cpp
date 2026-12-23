// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEngine.h"
#include "FEngMemory.h"
int FEngine::RecordPackageMarker(const char *name) {
    if (markerCount == 16) return 0;
    FECopyName(markers[markerCount++], name);
    return 1;
}
