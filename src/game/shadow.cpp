// AI-assisted reconstruction from GR8E69 shadow.cpp: a character's projected shadow. See docs/Rendering.md.
#pragma implementation "CharacterShadow.h"
#include "DwiContainers.h"
#include "profile.h"
#include <map>
#include "Sphere.h"
#include "VolFrustum.h"
#include "Projector.h"
#include "EAGLGCBuffer.h"
#include "EAGLDraw.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "CRC.h"
#include "CharacterShadow.h"
#include "BoxSetters.h"
#include "CharacterSkeleton.h"
#include "DrawContext.h"
#include "ParticleDef.h"
#include "SceneObjects.h"

unsigned int AssetCRC(char *);

static float g_FadeDistance = 30.0f;
static float g_ShadowAlpha = 0.5f;
static float g_ProjectionDistance = 3.0f;
static float g_ProjectionHeight = 1.5f;
static float g_ShadowScale = 0.5f;
static float g_zDeltaMin = 0.0f;
static float g_zDeltaMax = 1.0f;
static void *g_pImageData = 0;

void CCharacterShadow::Release() {
    if (projector) {
        projector->enabled250 = 0;
        CProjector::Destroy(projector);
        projector = 0;
    }
    field20 = 0;
    field10 = 0;
}

void CCharacterShadow::InitClass() {}

void CCharacterShadow::InitData() {
    if (!g_pImageData) {
        LevelFileContentsStruct_ *settings = TLT_FindNextResourceByType((TLTResourceID)25, 0);
        g_pImageData = TLT_LoadFileFromLevelBigFile(settings->data[30]->text, 0);
        LevelFileContentsStruct_ *shadow = TLT_FindNextResourceByType((TLTResourceID)27, 0);
        if (shadow->data[60]->value) {
            g_pImageData = TLT_LoadFileFromLevelBigFile(shadow->data[61]->text, 0);
            g_FadeDistance = shadow->data[62]->scalar;
            g_ShadowAlpha = shadow->data[63]->scalar;
            g_ProjectionDistance = shadow->data[64]->scalar;
            g_ShadowScale = shadow->data[65]->scalar;
            g_ProjectionHeight = shadow->data[66]->scalar;
            g_zDeltaMin = shadow->data[67]->scalar;
            g_zDeltaMax = shadow->data[68]->scalar;
        }
    }
}

CCharacterShadow::CCharacterShadow() {
    enabled = 1;
    scale = 1.0f;
    alpha = 0.0f;
    caster = 0;
    field10 = 0;
    projector = 0;
    field20 = 0;
    InitData();
}

CCharacterShadow::~CCharacterShadow() {
    Release();
}

void CCharacterShadow::InitProjector() {
    CProjector *existing = projector;
    if (!existing) {
        char name[] = "npcshadow";
        projector = CProjector::Create(AssetCRC(name), true);
        if (!projector) {
            field20 = projector;
            field10 = projector;
        } else {
            projector->enabled250 = 0;
        }
    }
}

static inline void Transform(const CVector3 &v, const CMatrix &m, CVector3 &q) {
    q.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x + m.row[3].x;
    q.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y + m.row[3].y;
    q.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z + m.row[3].z;
}
void CCharacterShadow::AttachProjector() {
    InitProjector();
    if (caster && projector) {
        CVector3 pos;
        if (hipJoints[0] > 0 && hipJoints[1] > 0) {
            const CMatrix *joints = caster->JointMatrices();
            pos = joints[hipJoints[0]].GetPos();
            pos += joints[hipJoints[1]].GetPos();
            pos *= 0.5f;
            CMatrix world;
            reinterpret_cast<ISceneNode *>(caster)->GetTMLocalToWorld(world);
            CVector3 worldPosition;
            Transform(pos, world, worldPosition);
            pos = worldPosition;
        } else {
            reinterpret_cast<ISceneNode *>(caster)->GetPosition(pos);
        }
        CVector3 &origin = pos;
        origin.z += 3.0f;
        CMatrix matrix(1);
        matrix.SetPos(origin);
        matrix.SetRight(CVector3(1.0f, 0.0f, 0.0f));
        matrix.SetFront(CVector3(0.0f, 0.0f, -1.0f));
        matrix.SetUp(CVector3(0.0f, 1.0f, 0.0f));
        projector->SetTMLocalToWorld(matrix);
    }
}

// A CAnimObject's skeleton lies at +0x88; the view here needs only that.
static inline EALA::Character::Skeleton *SkeletonOf(CAnimObject *object) {
    return (EALA::Character::Skeleton *)((char *)object + 0x88);
}
void CCharacterShadow::SetShadowCaster(CAnimObject *object) {
    caster = object;
    hipJoints[0] = SkeletonOf(caster)->FindJoint("JO_hip_L");
    hipJoints[1] = SkeletonOf(caster)->FindJoint("JO_hip_R");
    InitProjector();
}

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

void CCharacterShadow::Update(float) { AttachProjector(); }

unsigned int CCharacterShadow::IsDrawEnabled() const { return enabled; }
