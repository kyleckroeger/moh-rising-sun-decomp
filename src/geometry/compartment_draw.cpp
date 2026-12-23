// AI-assisted partial GR8E69 reconstruction. See docs/Rendering.md.
#include "CompartmentStorage.h"
#include "CompartmentInstanceData.h"
#include "PartitionNodes.h"
#include "Camera.h"
#include "DrawContext.h"
#include "LightCache.h"
#include "Light.h"

// The root box test follows compartment_cull.cpp, adapted from Frontline (CC0).
extern CFrustum *g_pFrustum;
int GetFrameCount();

class CNormColor {
  public:
    float r, g, b, a;
};
struct DrawCommand {
    unsigned int key, second, unknown08;
    CCompartment *owner;
    EAGL::Model *model;
    int type;
    union {
        unsigned int modelIndex;
        InstanceDef::Variation *variation;
    };
    void (*execute)(CDrawContext &, void **);
};
struct VisibleLights {
    CLight **start;
    int unknown, count;
    CLight **begin() const { return start; }
    CLight **end() const { return start + count; }
};
struct CompartmentLights {
    struct Entry {
        CLight *light;
        int index;
    };
    Entry *start;
    int unknown, count, capacity, owned, unknown14;

    CompartmentLights(int grow = -1) : start(0), unknown(0), count(0), capacity(0), owned(1), unknown14(grow) {}
    ~CompartmentLights() {
        if (owned && start) {
            DWI_free(start);
        }
    }
    void Bind(Entry *storage, int limit) {
        if (owned && start) {
            DWI_free(start);
        }
        start = storage;
        capacity = limit;
        owned = 0;
    }
    void Add(const Entry &entry) { start[count++] = entry; }
};
// GR8E69 stores this box as packed XYZ triples after a three-word prefix.
struct CompartmentBounds {
    float half[3];
    float right[3];
    float front[3];
    float up[3];
    float center[3];
};

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

static inline bool FarFrom(float x, float y, float z, float hx, float hy, float hz, float radius) {
    float distance = 0.0f;
    float d;
    if (!(x <= hx)) {
        d = x - hx;
        distance = d * d;
    }
    if (!(y <= hy)) {
        d = y - hy;
        distance += d * d;
    }
    if (!(z <= hz)) {
        d = z - hz;
        distance += d * d;
    }
    return distance > radius * radius;
}

static inline bool OutsideLight(const CompartmentBounds &bounds, CLight &light) {
    CVector3 center(bounds.center[0], bounds.center[1], bounds.center[2]);
    CVector3 delta;
    light.GetPosition(delta);
    delta -= center;
    CVector3 projected;
    CVector3 x(bounds.right[0], bounds.right[1], bounds.right[2]);
    CVector3 y(bounds.front[0], bounds.front[1], bounds.front[2]);
    CVector3 z(bounds.up[0], bounds.up[1], bounds.up[2]);
    float dx = Dot(x, delta);
    float dy = Dot(y, delta);
    float dz = Dot(z, delta);
    projected.x = __builtin_fabsf(dx);
    projected.y = __builtin_fabsf(dy);
    projected.z = __builtin_fabsf(dz);
    return FarFrom(projected.x, projected.y, projected.z, bounds.half[0], bounds.half[1], bounds.half[2], light.radius);
}

static inline void BeginLightSlot(int key) {
    if (CLightCache::ms_iCurrFrame != GetFrameCount()) {
        CLightCache::ms_iCurrFrame = GetFrameCount();
        CLightCache::ms_iCurrSlot = CLightCache::ms_iLastSlot = 0;
        for (int i = 3; i >= 0; --i)
            CLightCache::ms_slots[i].index = 0;
    } else {
        // The compiled code still tests this flag, which no path here sets.
        bool found = false;
        for (int i = 0; i < 4; ++i) {
            CLightCache::Slot &slot = CLightCache::ms_slots[i];
            if (key == slot.index) {
                CLightCache::ms_iCurrSlot = i;
                slot.block.Reset();
                return;
            }
        }
        if (!found)
            CLightCache::ms_iCurrSlot = ++CLightCache::ms_iLastSlot;
    }
    CLightCache::Slot &slot = CLightCache::ms_slots[CLightCache::ms_iCurrSlot];
    slot.index = key;
    slot.block.Reset();
}

// A matrix with the in-place multiply inlined; the name is descriptive.
struct ViewMatrix : public CMatrix {
    CMatrix &operator=(const CMatrix &other) { return CMatrix::operator=(other); }
    void MultiplyBy(const CMatrix &other) {
        CMatrix::s_TempMat = *this;
        Multiply(CMatrix::s_TempMat, other);
    }
};
static inline void GetCenter(const EAGL::Model *model, CVector3 &out) {
    out.x = model->boundCenter.x;
    out.y = model->boundCenter.y;
    out.z = model->boundCenter.z;
}
static inline void Delta(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

void CCompartment::Draw(CDrawContext &context) {
    g_pFrustum = &context.sceneCamera->frustum;
    for (AnimShape *shape = animShapes.begin(); shape != animShapes.end(); ++shape) {
        shape->RebindTARs();
    }
    for (AnimShape *shape = swapShapes.begin(); shape != swapShapes.end(); ++shape) {
        shape->RebindTARs();
    }
    if (!models.empty()) {
        if (primerTable->root) {
            BeginLightSlot((int)this);
            // The original binds a fixed 16-entry workspace and does not clamp the input.
            CompartmentLights::Entry entries[16];
            CompartmentLights lights;
            lights.Bind(entries, 16);
            ms_pLights = &lights;
            unsigned int mask = 0;
            int index = 0;
            PartitionNode *root = (PartitionNode *)primerTable->root;
            for (CLight **it = ((VisibleLights *)context.visibleLists[0])->begin();
                 it != ((VisibleLights *)context.visibleLists[0])->end(); ++it) {
                CLight *light = *it;
                if (OutsideLight(*(const CompartmentBounds *)&root->words[2], *light)) {
                    continue;
                }
                CompartmentLights::Entry entry;
                entry.light = *it;
                entry.index = index;
                lights.Add(entry);
                mask |= 1U << index++;
                CVector3 position;
                light->GetPosition(position);
                CNormColor color = *(CNormColor *)&light->color;
                CLightCache::ms_slots[CLightCache::ms_iCurrSlot].block.AddLight(color, position, light->radius);
            }
            CullTreeNodes((PartitionNode *)primerTable->root, 1023, mask);
            EnableOrDisablePrimers(0);
            EnableOrDisablePrimers(1);
        }
        for (unsigned int i = 0; i < models.size(); ++i) {
            DrawCommand command;
            command.execute = DrawCompartment;
            command.owner = this;
            command.model = models[i];
            command.modelIndex = i;
            if (i) {
                CVector3 point, delta;
                GetCenter(models[i], point);
                Delta(delta, point, context.sceneCamera->localToWorld.GetPos());
                command.key = (int)delta.LengthSquared();
                command.second = (unsigned int)models[i];
                context.AddCommand((ERenderBins)8, command);
            } else {
                command.key = (unsigned int)models[0];
                context.AddCommand((ERenderBins)3, command);
            }
        }
    }

    // Instance variations carry their own 4x4 transform and draw parameters.
    if (!instanceModels.empty()) {
        CMatrix *saved = context.modelView;
        for (unsigned int i = 0; i < instanceModels.size(); ++i) {
            int count = primerTable->instances->entries[i]->variationCount;
            for (int j = 0; j < count; ++j) {
                COORD3 center;
                ViewMatrix view;
                context.modelView = (CMatrix *)&primerTable->instances->entries[i]->variations[j];
                view = *context.modelView;
                view.MultiplyBy(*context.camera);
                instanceModels[i].SetModelMatrix(*(MATRIX4 *)&view);
                float radius;
                instanceModels[i].GetBoundingSphere(center, radius);

                DrawCommand command;
                CVector3 delta;
                Delta(delta, context.modelView->GetPos(), context.sceneCamera->localToWorld.GetPos());
                float distance = delta.LengthSquared();
                EAGL::Model *model = GetInstanceModel(i, j);
                command.execute = DrawInstance;
                command.key = (int)distance;
                command.second = (unsigned int)model;
                command.owner = this;
                command.model = model;
                command.type = primerTable->instances->entries[i]->type;
                command.variation = &primerTable->instances->entries[i]->variations[j];
                context.AddCommand((ERenderBins)9, command);
            }
        }
        context.modelView = saved;
    }
}
