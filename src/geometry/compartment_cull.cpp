// AI-assisted adaptation of Frontline src/game/compartment.cpp (CC0). See docs/Rendering.md.
#ifdef DECOMP_COMPARE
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
class CActiveLightIndices {
  public:
    int index[4];
    void SetLightIndex(int, int);
    void Clear() { index[0] = index[1] = index[2] = index[3] = -1; }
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
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline int Outside(const CompartmentBounds &bounds, unsigned int mask, unsigned int *intersecting) {
    *intersecting = 0;
    if (!g_pFrustum) {
        return 1;
    }
    if (!mask) {
        return 0;
    }
    CVector3 half(bounds.half[0], bounds.half[1], bounds.half[2]);
    CVector3 axisX(bounds.right[0], bounds.right[1], bounds.right[2]);
    CVector3 axisY(bounds.front[0], bounds.front[1], bounds.front[2]);
    CVector3 axisZ(bounds.up[0], bounds.up[1], bounds.up[2]);
    CVector3 center(bounds.center[0], bounds.center[1], bounds.center[2]);
    const CPlane *plane = g_pFrustum->planes;
    for (int i = 0; i < 10; ++i, ++plane) {
        unsigned int bit = 1U << i;
        if (mask & bit) {
            CVector3 projected;
            projected.x = __builtin_fabsf(Dot(axisX, plane->normal));
            projected.y = __builtin_fabsf(Dot(axisY, plane->normal));
            projected.z = __builtin_fabsf(Dot(axisZ, plane->normal));
            float reach = Dot(projected, half);
            float distance = Dot(plane->normal, center) - plane->distance;
            if (distance > reach) {
                return 1;
            }
            if (!(distance < -reach)) {
                *intersecting |= bit;
            }
        }
    }
    return 0;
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
    projected.x = __builtin_fabsf(Dot(x, delta));
    projected.y = __builtin_fabsf(Dot(y, delta));
    projected.z = __builtin_fabsf(Dot(z, delta));
    float distance = 0;
    if (!(projected.x <= bounds.half[0])) {
        float d = projected.x - bounds.half[0];
        distance = d * d;
    }
    if (!(projected.y <= bounds.half[1])) {
        float d = projected.y - bounds.half[1];
        distance += d * d;
    }
    if (!(projected.z <= bounds.half[2])) {
        float d = projected.z - bounds.half[2];
        distance += d * d;
    }
    return !(distance <= light.radius * light.radius);
}
static inline void Collect(CActiveLightIndices &out, CompartmentLights &lights, unsigned mask) {
    out.Clear();
    int i = 0, count = 0;
    for (CompartmentLights::Entry *it = lights.begin(); it != lights.end(); ++it, ++i) {
        if (mask & (1U << i)) {
            if (count >= 4) {
                break;
            }
            out.SetLightIndex(count++, it->index);
        }
    }
}
void CCompartment::CullTreeNodes(PartitionNode *node, unsigned int planes, unsigned int lights) {
    const CompartmentBounds &bounds = *(const CompartmentBounds *)&node->words[2];
    unsigned int intersecting;
    if (Outside(bounds, planes, &intersecting) == 1) {
        if (node->words[1] & 0x800) {
            HideNodes(node);
        }
        return;
    }
    unsigned int mask = lights;
    if (mask) {
        int i = 0;
        for (CompartmentLights::Entry *it = ms_pLights->begin(); it != ms_pLights->end(); ++it, ++i) {
            unsigned bit = 1U << i;
            if (lights & bit) {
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
        if (mask) {
            Collect(active, *ms_pLights, mask);
        }
        int count = models.end() - models.begin();
        LeafNode::Table *table = ((LeafNode *)node)->table;
        bool show = !(node->words[1] & 0x800);
        for (int part = 0; part < count; part++) {
            EAGL::Model *model = models.start[part];
            LeafNode::Group *group = ((LeafNode::Group **)table)[1 + part];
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
}

#endif
