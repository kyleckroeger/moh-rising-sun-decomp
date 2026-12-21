// AI-assisted partial reconstruction from GR8E69. See docs/SceneObjects.md.
#if defined(DECOMP_COMPARE)
#include "WorldRequest.h"

void CWorldObject::StartLoadingCompartment(int index) {
    if (Requests(this).count == Requests(this).capacity) {
        for (WorldRequests::iterator it = Requests(this).begin(); it != Requests(this).end(); ++it) {
            if ((*it).cancelled) {
                CancelRequestImmediately(it);
                break;
            }
        }
    }
    SRequest r;
    r.index = index;
    r.state = 0;
    r.file = 0;
    r.operation = 0;
    r.reuseBlock = 0;
    r.cancelled = 0;
    r.block = 0;
    r.cursor = 0;
    r.afterCpt = 0;
    r.position = 0;
    r.cpt = 0;
    r.cdb = 0;
    r.compartment = 0;
    Requests(this).push_back(r);
    compartmentCount++;
}
#endif
