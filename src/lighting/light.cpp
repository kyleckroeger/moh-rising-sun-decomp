#pragma implementation "Light.h"
// AI-assisted reconstruction of source/gfx/light.cpp; see docs/LightVolumes.md.
#include "profile.h"
#include <map>
#include "CRC.h"
#include "Light.h"
#include "DwiContainers.h"
#include "Sphere.h"
#include "DwiNew.h"
#include "DrawContext.h"
#include "EAGLDynamicLoader.h"
#include "LightVisitor.h"
#include "BasisRotation.h"
#include "InstancedAnimLight.h"
#include "SceneObjects.h"

struct LightDirection {
    float x, y, z, w;
};
struct LightChannels {
    float a, r, g, b;
    LightChannels() {}
    LightChannels(float red, float green, float blue, float alpha) : a(alpha), r(red), g(green), b(blue) {}
};
struct BlockColor {
    float r, g, b, a;
};
struct ObjectLightBlock {
    LightDirection dirs[3];
    BlockColor colors[4]; // The three directional colours, then the ambient one.
    ObjectLightBlock() {
        int i;
        for (i = 0; i < 3; ++i) {
            dirs[i].x = dirs[i].y = dirs[i].z = dirs[i].w = 0.0f;
            colors[i].r = colors[i].g = colors[i].b = 0.0f;
        }
        colors[i].r = colors[i].g = colors[i].b = 0.0f;
    }
} __attribute__((aligned(16)));
static int g_bReady = 0;
static CAnimLightManager g_AnimLightManager;
static ObjectLightBlock g_MOHLightBlock;

// An ambient light and three directional ones, used where no light volume applies.
BPDLight g_DefaultLights[4] = {
    {1, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {16.0f, 16.0f, 16.0f}, 1.0f},
    {2, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, 1.0f},
    {2, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {64.0f, 64.0f, 64.0f}, 1.0f},
    {2, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {128.0f, 128.0f, 128.0f}, 1.0f},
};
BPDLightVolume g_DefaultLightVolume = {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, 0, 0, 4, g_DefaultLights, 0};

static float Clamp0to1(const float &value) {
    if (value > 1.0f)
        return 1.0f;
    if (value >= 0.0f)
        return value;
    return 0.0f;
}

struct VisibleLights {
    CLight **items;
    int unknown, count;
    CLight **begin() const { return items; }
    CLight **end() const { return items + count; }
};
static inline void SetAmbient(const LightChannels &color) {
    g_MOHLightBlock.colors[3].r = color.r;
    g_MOHLightBlock.colors[3].g = color.g;
    g_MOHLightBlock.colors[3].b = color.b;
    g_MOHLightBlock.colors[3].a = color.a;
}
static inline void SetLight(ObjectLightBlock &block, int i, const LightDirection &v,
                            const LightChannels &c) {
    block.dirs[i] = v;
    block.colors[i].r = c.r;
    block.colors[i].g = c.g;
    block.colors[i].b = c.b;
    block.colors[i].a = c.a;
}
static inline float Luma(float r, float g, float b) {
    return r * 0.3f + g * 0.59f + b * 0.11f;
}
static inline void DirectionOf(LightDirection &v, float x, float y, float z, float w = 1.0f) {
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
}
static inline VisibleLights &Visible(CDrawContext *ctx) {
    return *(VisibleLights *)ctx->visibleLists[0];
}

void CLight::SetLightBlock(BPDLightVolume *volume, CDrawContext *context, float alpha) {
    LightDirection direction;
    int dimmest = 0, slot = 0;
    float fillR, fillG, fillB;
    fillR = 0.0f;
    fillG = 0.0f;
    fillB = 0.0f;
    float lowest = 3.402823466e38f; // FLT_MAX
    if (volume) {
        BPDLight *light = volume->lights;
        for (int i = 0; i < volume->lightCount; i++, light++) {
            switch (light->type) {
            case 0:
                break;
            case 1: {
                float r = light->intensity * light->color[0], g = light->intensity * light->color[1],
                      b = light->intensity * light->color[2];
                float ar = r * 0.5f, ag = g * 0.5f, ab = b * 0.5f;
                fillR = r * 1.75f;
                fillG = g * 1.75f;
                fillB = b * 1.75f;
                LightChannels color(Clamp0to1(ar), Clamp0to1(ag), Clamp0to1(ab), Clamp0to1(alpha));
                SetAmbient(color);
                break;
            }
            case 2: {
                DirectionOf(direction, light->direction[0], light->direction[1], light->direction[2]);
                float r = light->intensity * light->color[0], g = light->intensity * light->color[1],
                      b = light->intensity * light->color[2];
                float brightness = Luma(r, g, b);
                if (!(brightness > lowest)) {
                    dimmest = slot;
                    lowest = brightness;
                }
                if (brightness <= 0.0f) {
                    break;
                }
                LightChannels color(Clamp0to1(r), Clamp0to1(g), Clamp0to1(b), Clamp0to1(alpha));
                SetLight(g_MOHLightBlock, slot, direction, color);
                ++slot;
                break;
            }
            }
        }
    }
    DirectionOf(direction, 0.8f, 0.566f, 0.2f);
    if (slot <= 1) {
        LightChannels color(Clamp0to1(fillR), Clamp0to1(fillG), Clamp0to1(fillB), Clamp0to1(alpha));
        SetLight(g_MOHLightBlock, slot, direction, color);
        ++slot;
    } else if (!(fillR * 0.3f + fillG * 0.59f + fillB * 0.11f <= lowest)) {
        LightChannels color(Clamp0to1(fillR), Clamp0to1(fillG), Clamp0to1(fillB), Clamp0to1(alpha));
        SetLight(g_MOHLightBlock, dimmest, direction, color);
    }
    // Point lights use free slots before replacing the original slots in reverse order.
    int count = slot;
    int append = 1;
    if (slot == 3) {
        append = 0;
        slot = 2;
    }
    if (context) {
        CVector3 origin, delta, position;
        origin = context->modelView->GetPos();
        for (CLight **it = Visible(context).begin(); it != Visible(context).end(); ++it) {
            CLight *light = *it;
            light->GetPosition(position);
            float distance = position.DistanceSquared(origin);
            float radius = light->radius;
            radius *= radius;
            if (!(distance >= radius)) {
                delta.x = position.x - origin.x;
                delta.y = position.y - origin.y;
                delta.z = position.z - origin.z;
                float d = sqrtf(delta.LengthSquared());
                if (d != 0.0f) {
                    float s = 1.0f / d;
                    delta.x *= s;
                    delta.y *= s;
                    delta.z *= s;
                }
                LightDirection v;
                DirectionOf(v, delta.x, delta.y, delta.z);
                float w = (1.0f - distance / radius) * (1.0f / 255.0f);
                LightChannels color(Clamp0to1(light->color.r * w), Clamp0to1(light->color.g * w),
                                    Clamp0to1(light->color.b * w), Clamp0to1(alpha));
                SetLight(g_MOHLightBlock, slot, v, color);
                if (append) {
                    slot++;
                } else {
                    slot--;
                }
                if (slot < 0) {
                    break;
                }
                if (slot >= 3) {
                    if (!count) {
                        break;
                    }
                    slot = count - 1;
                    append = 0;
                }
            }
        }
    }
    // The reverse pass can only begin after all three slots have been populated.
    if (!append) {
        slot = 3;
    }
    for (int i = slot; i < 3; i++) {
        LightDirection d = {0.0f};
        LightChannels c(0.0f, 0.0f, 0.0f, 1.0f);
        SetLight(g_MOHLightBlock, i, d, c);
    }
}

void CLight::InitClass(CScene *scene) {
    g_AnimLightManager.InitClass(scene);
    EAGL::DynamicLoader::RegisterVar("g_pMOHLightBlock", &g_MOHLightBlock);
    g_bReady = 1;
}

void CLight::ShutdownClass() {
    g_AnimLightManager.ShutdownClass();
    EAGL::DynamicLoader::UnRegisterVar("g_pMOHLightBlock");
    g_bReady = 0;
}

void CLight::ResetClass() {
    g_AnimLightManager.ResetClass();
}

void CLight::Register(void *patterns, int count) {
    g_AnimLightManager.patterns = patterns;
    g_AnimLightManager.patternCount = count;
}

// CLight's creation entry points, which forward to the animated-light manager.

CLight *CLight::Create(unsigned int id) {
    return g_AnimLightManager.Create(id);
}

CLight *CLight::Create(void *properties) {
    return g_AnimLightManager.Create((MOH_animatedLight_Struct *)properties);
}

void CLight::Destroy() {}

void CLight::DestroyByPropertyID(unsigned int id) {
    CDestroyByID visitor(id);
    do {
        visitor.Reset();
        g_scene.VisitAllLights(visitor);
    } while (visitor.Found());
}

// Leave the scene first if still in it, then use the subject's countdown.
void CLight::MarkForDestruction(int countdown) {
    if (g_scene.IsNodeInScene(this))
        g_scene.Remove(*this);
    ISubject::MarkForDestruction(countdown);
}

void CLight::HandleEvent(ISubject *subject, ESubjectEvent event) {
    switch ((int)event) {
    case 1:
    case 2: {
        CMatrix m;
        ((ISceneNode *)subject)->GetTMLocalToWorld(m);
        SetTMLocalToWorld(m);
        break;
    }
    case 4:
    case 8:
        Detach();
        MarkForDestruction(3);
        break;
    }
}

BPDLightVolume *CLight::GetDefaultLightVolume() { return &g_DefaultLightVolume; }

extern "C" float sqrtf(float);

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline float GetZ(const CVector3 &v) { return v.z; }

void CLight::SetDefaultLight(EDefaultLights index, const CVector3 &direction, CColor color, float intensity) {
    CVector3 dir(direction);
    Normalize(dir);
    g_DefaultLights[index].direction[0] = dir.x;
    g_DefaultLights[index].direction[1] = dir.y;
    g_DefaultLights[index].direction[2] = GetZ(dir);
    g_DefaultLights[index].color[0] = (unsigned int)color.r * (1.0f / 255.0f);
    g_DefaultLights[index].color[1] = (unsigned int)color.g * (1.0f / 255.0f);
    g_DefaultLights[index].color[2] = (unsigned int)color.b * (1.0f / 255.0f);
    g_DefaultLights[index].intensity = intensity;
}

CLight::CLight()
    : previousLight(0), nextLight(0), localToWorld(1) {
    color.SetBlack();
    field_d8 = 90.0f;
    radius = 10.0f;
}

// Two functions that the original linker dropped: their 0.0f, 1.0f and 1.0f are still between the constants of the
// constructor and IsVisible. What they did is unknown; these bodies are guesses.
CVector3 CLight::RemovedFunction1() const { return CVector3(0.0f, 0.0f, 0.0f); }
CVector3 CLight::RemovedFunction2() const { return localToWorld.GetPos(); }

// CLight's destructor and the update that follows a parent's transform.

CLight::~CLight() {
}

static inline void PostMultiply(CMatrix &m, const CMatrix &other) {
    CMatrix::s_TempMat = m;
    m.Multiply(other, CMatrix::s_TempMat);
}

void CLight::BeginUpdate(float) {
    if (parent) {
        parent->GetTMLocalToWorld(localToWorld);
        PostMultiply(localToWorld, attachTransform);
    }
}

void CLight::AttemptUpdate(float) {}
void CLight::CommitUpdate() {}
// Follow node from now on: keep the given offset, or use an identity offset and
// take the node's world matrix at once; then observe the node and move under it.
int CLight::Attach(ISceneNode &node, CMatrix *offset, unsigned int slot) {
    attachSlot = slot;
    if (offset) {
        attachTransform = *offset;
    } else {
        attachTransform.Ident();
        node.GetTMLocalToWorld(localToWorld);
    }
    Assign(&node);
    parent = &node;
    g_scene.Remove(*this);
    g_scene.Add(*this, &node);
    return 1;
}
// Stop observing and following the parent.
int CLight::Detach() {
    Assign(0);
    parent = 0;
    return 1;
}
// Test a sphere of the light's radius around its position.
int CLight::IsVisible(CDrawContext &context) const {
    CVector3 position;
    GetPosition(position);
    CVolSphere sphere(radius, position);
    return sphere.TestVisibility(context);
}
void CLight::Reset() { localToWorld.Ident(); }
void CLight::PreTransform(const CMatrix &matrix) {
    CMatrix::s_TempMat = localToWorld;
    localToWorld.Multiply(matrix, CMatrix::s_TempMat);
}
void CLight::Transform(const CMatrix &matrix) {
    CMatrix::s_TempMat = localToWorld;
    localToWorld.Multiply(CMatrix::s_TempMat, matrix);
}
void CLight::SetTMLocalToWorld(const CMatrix &matrix) { localToWorld = matrix; }
void CLight::SetPosition(const CVector3 &position) { localToWorld.SetPos(position); }
void CLight::SetBasis(const CVector3 &right, const CVector3 &front, const CVector3 &up) {
    localToWorld.SetRight(right);
    localToWorld.SetFront(front);
    localToWorld.SetUp(up);
}
void CLight::Move(const CVector3 &offset) { localToWorld.Translate(offset); }
void CLight::Rotate(const CVector3 &axis, float angle) { localToWorld.Rotate(axis, angle); }

void CLight::Pitch(float angle) {
    RotatePitch(localToWorld, angle);
}

void CLight::Roll(float angle) {
    RotateRoll(localToWorld, angle);
}

void CLight::Yaw(float angle) {
    RotateYaw(localToWorld, angle);
}

void CLight::Orthonormalize() { localToWorld.Orthonormalize(); }
void CLight::GetTMLocalToWorld(CMatrix &out) const { out = localToWorld; }
void CLight::GetPosition(CVector3 &v) const { v = localToWorld.GetPos(); }
void CLight::GetRightward(CVector3 &v) const { v = localToWorld.GetRight(); }
void CLight::GetForward(CVector3 &v) const { v = localToWorld.GetFront(); }
void CLight::GetUpward(CVector3 &v) const { v = localToWorld.GetUp(); }

// Adapted from Frontline src/game/light.cpp (CC0). See docs/research/frontline-mid.md.
CPropertyAnimLight::CPropertyAnimLight(MOH_animatedLight_Struct *data)
    : record(data), frame(0), reverse(0) {
    SetPosition(CVector3(*(const float *)(data->core.unknown00 + 0x10),
                         *(const float *)(data->core.unknown00 + 0x14),
                         *(const float *)(data->core.unknown00 + 0x18)));
    radius = data->core.field2e * 0.0625f;
}

CPropertyAnimLight::~CPropertyAnimLight() {}
void CPropertyAnimLight::InitFromProperty() {}
void CPropertyAnimLight::Destroy() {
    CLight::Destroy();
    g_AnimLightManager.Destroy(this);
}

static inline float Blue(const LightColor &color) { return color.b; }

void CPropertyAnimLight::BeginUpdate(float step) {
    int ticks = (int)step;
    switch (record->field70) {
    case 0:
        frame += ticks;
        if (frame >= record->field72) {
            frame = record->field72 - 1;
            MarkForDestruction(0);
        }
        break;
    case 1:
        frame += ticks;
        while (frame >= record->field72)
            frame -= record->field72;
        break;
    case 2:
        // Mirror the endpoint rules, including the jump from zero back to frame one.
        while (ticks--) {
            if (reverse) {
                if (--frame <= 0) {
                    frame = 1;
                    reverse = 0;
                }
            } else {
                if (++frame >= record->field72) {
                    frame = record->field72 - 2;
                    reverse = 1;
                }
            }
        }
        break;
    }
    const unsigned char *bytes = (const unsigned char *)&record->colours[frame];
    LightColor next((unsigned int)bytes[0], (unsigned int)bytes[1],
                    (unsigned int)bytes[2], (unsigned int)bytes[3]);
    color.r = next.r;
    color.g = next.g;
    color.b = Blue(next);
    color.a = next.a;
}

CInstancedAnimLight::CInstancedAnimLight(MOH_animatedLight_Struct *light) : CPropertyAnimLight(light) {}
void CInstancedAnimLight::Destroy() {
    CLight::Destroy();
    g_AnimLightManager.Destroy(this);
}

CAnimLightManager::CAnimLightManager() {}

void CAnimLightManager::InitClass(CScene *newScene) {
    scene = newScene;
    propertyLights.Init(10);
    instancedLights.Init(10);
}

void CAnimLightManager::ShutdownClass() {
    for (AnimLightPool::Node *light = instancedLights.active; light; light = light->next)
        scene->Remove(*light->Object());
    for (AnimLightPool::Node *light = propertyLights.First(); light; light = light->next)
        scene->Remove(*light->Object());
    scene = 0;
    propertyLights.Shutdown();
    instancedLights.Shutdown();
}

void CAnimLightManager::ResetClass() {
    for (AnimLightPool::Node *light = instancedLights.active; light; light = light->next)
        scene->Remove(*light->Object());
    for (AnimLightPool::Node *light = propertyLights.First(); light; light = light->next)
        scene->Remove(*light->Object());
    propertyLights.Reset();
    instancedLights.Reset();
}

CLight *CAnimLightManager::Create(unsigned int crc) {
    for (int i = 0; i < patternCount; i++) {
        if (((MOH_animatedLight_Struct *)patterns)[i].core.field48 == crc) {
            CLight *light = instancedLights.Alloc();
            if (!light)
                return 0;
            light = new (light) CInstancedAnimLight(&((MOH_animatedLight_Struct *)patterns)[i]);
            scene->Add(*light, 0);
            return light;
        }
    }
    return 0;
}

CLight *CAnimLightManager::Create(MOH_animatedLight_Struct *record) {
    CPropertyAnimLight *light = propertyLights.Alloc();
    if (light) {
        (new (light) CPropertyAnimLight(record))->InitFromProperty();
        scene->Add(*light, 0);
        return light;
    }
    return 0;
}

void CAnimLightManager::Destroy(CInstancedAnimLight *light) { instancedLights.Free(light); }
void CAnimLightManager::Destroy(CPropertyAnimLight *light) { propertyLights.Free(light); }
