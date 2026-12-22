// AI-assisted adaptation of Frontline src/game/compartment.cpp (CC0). See docs/Rendering.md.
#include "profile.h"
#include <vector>
#include "Compartment.h"
#include "PartitionNodes.h"
#include "EAGLModel.h"
#include "Frustum.h"
#include "Light.h"
extern CFrustum *g_pFrustum;
struct CompartmentLights {
    struct Entry {
        CLight *light;
        int index;
    };
    Entry *start;
    int unknown, count;
    Entry *begin() const { return start; }
    Entry *end() const { return start + count; }
};
#include "ActiveLightIndices.h"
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

static inline int Outside(const CompartmentBounds &bounds, unsigned int mask, unsigned int *intersecting) {
    *intersecting = 0;
    if (!g_pFrustum)
        return 1;
    if (!mask)
        return 0;
    CVector3 half(bounds.half[0], bounds.half[1], bounds.half[2]);
    CVector3 axisX(bounds.right[0], bounds.right[1], bounds.right[2]);
    CVector3 axisY(bounds.front[0], bounds.front[1], bounds.front[2]);
    CVector3 axisZ(bounds.up[0], bounds.up[1], bounds.up[2]);
    CVector3 center(bounds.center[0], bounds.center[1], bounds.center[2]);
    const CPlane *plane = g_pFrustum->planes;
    for (int i = 0; i < 10; ++plane, ++i) {
        unsigned int bit = 1U << i;
        if (mask & bit) {
            CVector3 projected;
            float x = Dot(axisX, plane->normal);
            float y = Dot(axisY, plane->normal);
            float z = Dot(axisZ, plane->normal);
            projected.x = __builtin_fabsf(x);
            projected.y = __builtin_fabsf(y);
            projected.z = __builtin_fabsf(z);
            float reach = projected.x * half.x;
            reach += projected.y * half.y;
            reach += projected.z * half.z;
            float distance = Dot(plane->normal, center) - plane->distance;
            if (distance > reach)
                return 1;
            if (!(distance < -reach))
                *intersecting |= bit;
        }
    }
    return 0;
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
    return !(distance <= radius * radius);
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

static inline EAGL::Model *&ModelAt(EAGL::Model **start, int n) { return start[n]; }

static inline void Collect(CActiveLightIndices &out, CompartmentLights &lights, unsigned mask) {
    if (!mask)
        return;
    out.Clear();
    int i = 0, count = 0;
    for (CompartmentLights::Entry *it = lights.begin(); it != lights.end(); ++it, ++i) {
        unsigned int bit = 1U << i;
        if (mask & bit) {
            if (count >= 4) {
                break;
            }
            out.SetLightIndex(count++, it->index);
        }
    }
}

void CCompartment::CullTreeNodes(PartitionNode *node, unsigned int planes, unsigned int lights) {
    unsigned int intersecting;
    int outside = Outside(*(const CompartmentBounds *)&node->words[2], planes, &intersecting);
    if (outside != 1) {
        unsigned int mask = lights;
        if (mask) {
            int i = 0;
            for (CompartmentLights::Entry *it = ms_pLights->begin(); it != ms_pLights->end(); ++it, ++i) {
                unsigned bit = 1U << i;
                if (lights & bit) {
                    const CompartmentBounds &bounds = *(const CompartmentBounds *)&node->words[2];
                    if (OutsideLight(bounds, *it->light)) {
                        mask &= ~bit;
                        if (!mask) {
                            break;
                        }
                    }
                }
            }
        }
        switch (node->words[0]) {
        case 0:
        default: {
            BranchNode *branch = (BranchNode *)node;
            if (branch->children[0]) {
                CullTreeNodes((PartitionNode *)branch->children[0], intersecting, mask);
            }
            if (branch->children[1]) {
                CullTreeNodes((PartitionNode *)branch->children[1], intersecting, mask);
            }
            break;
        }
        case 1: {
            CActiveLightIndices active;
            Collect(active, *ms_pLights, mask);
            int count = models.end() - models.begin();
            LeafNode::Table *table = ((LeafNode *)node)->table;
            bool show = !(node->words[1] & 0x800);
            for (int part = 0; part < count; part++) {
                EAGL::Model *model = ModelAt(models.start, part);
                LeafNode::Group **slot = (LeafNode::Group **)table + part;
                LeafNode::Group *group = slot[1];
                if (!group) {
                    continue;
                }
                for (int i = 0; i < group->count; i++) {
                    unsigned *entry = group->records[i].words;
                    if (show) {
                        model->GetGroup(entry[0])->visible = 1;
                    }
                    unsigned short kind = 3;
                    if (entry[3] && mask) {
                        *(CActiveLightIndices *)entry[3] = active;
                        if (entry[2] & 2) {
                            kind = 4;
                        }
                    }
                    if (entry[4]) {
                        *(unsigned short *)entry[4] = kind;
                    }
                }
            }
            break;
        }
        }
        node->words[1] |= 0x800;
    } else if (node->words[1] & 0x800) {
        HideNodes(node);
    }
}
