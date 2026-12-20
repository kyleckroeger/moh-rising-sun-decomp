// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "CharacterShadow.h"
#include "BoxSetters.h"
#include "DrawContext.h"
#include "Projector.h"
extern float g_FadeDistance, g_ShadowAlpha, g_ProjectionDistance, g_ShadowScale, g_ProjectionHeight;
struct ShadowList {
    CCharacterShadow **items;
    int unknown, count;
    void Add(CCharacterShadow *shadow) { items[count++] = shadow; }
};
static inline void Resize(CProjector &p, const CVolBox &b) {
    float width = __builtin_fabsf(b.halfWidth * 2.0f);
    float depth = __builtin_fabsf(b.halfDepth * 2.0f);
    if (!(width <= 0.5f)) {
        width = 0.5f;
    }
    if (!(depth <= 0.5f)) {
        depth = 0.5f;
    }
    p.frustumParams[0] = width;
    p.frustumParams[1] = depth;
    p.UpdateProjection();
}

static inline const CVector3 &GetCenterRef(const CVolBox &box) {
    return box.center;
}
static inline float Width(const CVolBox &box) {
    return box.halfWidth * 2.0f;
}
static inline float Depth(const CVolBox &box) {
    return box.halfDepth * 2.0f;
}
static inline float Height(const CVolBox &box) {
    return box.halfHeight;
}
void CCharacterShadow::Draw(CDrawContext &context) {
    if (IsDrawEnabled()) {
        AttachProjector();
        if (!projector) {
            return;
        }
        projector->enabled250 = 1;
        ISceneNode *object = reinterpret_cast<ISceneNode *>(caster);
        CVolBox box =
            *reinterpret_cast<const CVolBox *>(object->GetWorldBoundingVolume((ISceneNode::EVolumeType)3));
        CVector3 center = GetCenterRef(box);
        CVector3 delta, camera;
        reinterpret_cast<ISceneNode *>(context.sceneCamera)->GetPosition(camera);
        delta.Set(center.x - camera.x, center.y - camera.y, center.z - camera.z);
        float distance = sqrtf(delta.LengthSquared());
        if (distance >= g_FadeDistance) {
            projector->enabled250 = 0;
            return;
        }
        alpha = (1.0f - distance / g_FadeDistance) * g_ShadowAlpha * scale;
        if (!(alpha > 0.01f)) {
            projector->enabled250 = 0;
            return;
        }
        float halfHeight = Height(box);
        box.SetWidth(Width(box) * g_ShadowScale);
        box.SetDepth(Depth(box) * g_ShadowScale);
        box.SetHeight(g_ProjectionDistance * 0.5f);
        center.z = center.z - halfHeight - Height(box) + g_ProjectionHeight;
        box.SetCenter(center);
        if (projector) {
            Resize(*projector, box);
            projector->shadowAlpha = alpha;
        }
        if (!box.TestVisibility(context)) {
            projector->enabled250 = 0;
            return;
        }
        static_cast<ShadowList *>(context.visibleLists[1])->Add(this);
    } else {
        projector->enabled250 = 0;
    }
}
