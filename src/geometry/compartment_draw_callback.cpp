// AI-assisted partial GR8E69 reconstruction. See docs/Rendering.md.
#ifdef DECOMP_COMPARE
#include "Compartment.h"
#include "EAGLModel.h"
class CLightCache {
  public:
    struct Vector {
        float x, y, z, w;
        Vector(const Vector &o) : x(o.x), y(o.y), z(o.z), w(o.w) {}
        Vector &operator=(const Vector &o) {
            x = o.x;
            y = o.y;
            z = o.z;
            w = o.w;
            return *this;
        }
    };
    struct Entry {
        Vector color, position;
        Entry operator=(const Entry &o) {
            color = o.color;
            position = o.position;
            return *this;
        }
    };
    struct CLightBlock {
        Entry lights[16];
        unsigned int unknown[4];
        int GetNumLights();
    };
    struct Slot {
        CLightBlock block;
        int index;
        unsigned int unknown214[3];
    };
    static Slot ms_slots[4];
    static CLightBlock ms_CompartmentLights;
};

static inline void LoadLights(CLightCache::CLightBlock &target, int index) {
    for (int i = 0; i < 4; i++) {
        if (index == CLightCache::ms_slots[i].index) {
            int count = CLightCache::ms_slots[i].block.GetNumLights();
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

#endif
