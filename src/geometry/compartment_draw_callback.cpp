// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "Compartment.h"
#include "EAGLModel.h"
#include "LightCache.h"

static inline void LoadLights(CLightCache::CLightBlock &target, int index) {
    // Select the first matching cache slot and copy only its active entries.
    CLightCache::Slot *slot = CLightCache::ms_slots;
    for (int i = 0; i < 4; i++, slot++) {
        if (index == slot->index) {
            int count = slot->block.GetNumLights();
            if (count) {
                for (int j = 0; j < count; ++j) {
                    target.lights[j] = CLightCache::ms_slots[i].block.lights[j];
                }
            }
            break;
        }
    }
}
void CCompartment::DrawCompartment(CDrawContext &, void **arguments) {
    int index = (int)arguments[0];
    EAGL::Model *model = (EAGL::Model *)arguments[1];
    LoadLights(CLightCache::ms_CompartmentLights, index);
    model->Draw(model->transform);
}
