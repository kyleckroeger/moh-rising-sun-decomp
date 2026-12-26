// AI-assisted reconstruction from GR8E69 camera.cpp.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#define GAME_CAMERA_STAND_INS // See Camera.h.
#include "Camera.h"
#include "DrawContext.h"
#include "EAGLDynamicLoader.h"
#include "Frustum.h"
#include "Screen.h"
#include <math.h>

const float CCamera::ASPECT_4x3 = 0.75f;
const float CCamera::ASPECT_16x9 = 0.5625f; // Inferred: no symbol names this word, and nothing reads it.

static int g_bReady = 0;
static CVector3 g_CameraPosition(0.0f, 0.0f, 0.0f);
static CMatrix g_WorldToCamera(1);

CCamera::CCamera(const CCamera &other)
    : nearClip(other.nearClip), farClip(other.farClip),
      projectionX(other.projectionX), projectionY(other.projectionY),
      localToWorld(other.localToWorld), worldToCamera(other.worldToCamera),
      cameraToClip(other.cameraToClip), perspective(other.perspective), field_160(1) {
    script = 0;
    worldToCameraValid = 0;
    cameraToClipValid = 0;
}

void DestroyBSObject(BSObject *);

CCamera::~CCamera() {
    if (script)
        DestroyBSObject(script);
    script = 0;
}

// CCamera's class setup: the loader variables for the camera position and world-to-camera matrix.
void CCamera::InitClass() {
    EAGL::DynamicLoader::RegisterVar("Camera::CameraPosition", &g_CameraPosition);
    EAGL::DynamicLoader::RegisterVar("Camera::WorldToCamera", &g_WorldToCamera);
    g_bReady = 1;
}

void CCamera::ShutdownClass() {
    EAGL::DynamicLoader::UnRegisterVar("Camera::CameraPosition");
    EAGL::DynamicLoader::UnRegisterVar("Camera::WorldToCamera");
    g_bReady = 0;
}

// CCamera::BeginUpdate has an empty body.
void CCamera::BeginUpdate(float) {}

void CCamera::AttemptUpdate(float) {
    if (!worldToCameraValid)
        UpdateWorldToCamera();
    if (!cameraToClipValid)
        UpdateCameraToClip();
    if (!worldToClipValid)
        UpdateWorldToClip();
    CVector3 position;
    GetPosition(position);
    if (extentMinX)
        extentMinX->value = position.x;
    if (extentMinY)
        extentMinY->value = position.y;
    if (extentMaxX)
        extentMaxX->value = position.x;
    if (extentMaxY)
        extentMaxY->value = position.y;
    g_WorldToCamera = worldToCamera;
    g_CameraPosition = position;
}

// CCamera's empty commit and draw hooks.
void CCamera::CommitUpdate() {}

void CCamera::Draw(CDrawContext &) {}

void CCamera::GetTMLocalToWorld(CMatrix &out) const { out = localToWorld; }

void CCamera::GetPosition(CVector3 &v) const {
    v = localToWorld.GetPos();
}

void CCamera::GetRightward(CVector3 &v) const {
    v = localToWorld.GetRight();
}

void CCamera::GetForward(CVector3 &v) const {
    v = localToWorld.GetFront();
}

void CCamera::GetUpward(CVector3 &v) const {
    v = localToWorld.GetUp();
}

// A camera is never drawn or visible.
unsigned int CCamera::IsDrawEnabled() const { return 0; }

int CCamera::IsVisible(CDrawContext &) const { return 0; }

void CCamera::PreTransform(const CMatrix &matrix) {
    CMatrix::s_TempMat = localToWorld;
    localToWorld.Multiply(matrix, CMatrix::s_TempMat);
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::Reset() {
    localToWorld.Ident();
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::Transform(const CMatrix &matrix) {
    CMatrix::s_TempMat = localToWorld;
    localToWorld.Multiply(CMatrix::s_TempMat, matrix);
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::SetTMLocalToWorld(const CMatrix &matrix) {
    localToWorld = matrix;
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::SetPosition(const CVector3 &position) {
    localToWorld.SetPos(position);
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::SetBasis(const CVector3 &right, const CVector3 &front, const CVector3 &up) {
    localToWorld.SetRight(right);
    localToWorld.SetFront(front);
    localToWorld.SetUp(up);
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::Move(const CVector3 &offset) {
    localToWorld.Translate(offset);
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::Rotate(const CVector3 &axis, float angle) {
    localToWorld.Rotate(axis, angle);
    worldToClipValid = worldToCameraValid = 0;
}

// Turns a matrix about one of its own axes and keeps its position. The nesting of inlines is what the registers show;
// the names of the outer three are those of Frontline's CMatrix functions.
static inline void RotateLocal(CMatrix &matrix, const CVector3 &axis, float angle) {
    CMatrix rotation;
    CVector3 position = matrix.GetPos();
    matrix.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    rotation.BuildRot(axis, angle);
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(rotation, CMatrix::s_TempMat);
    matrix.SetPos(position);
}

static inline void RotateX(CMatrix &matrix, float angle) { RotateLocal(matrix, CVector3(1.0f, 0.0f, 0.0f), angle); }
static inline void RotateY(CMatrix &matrix, float angle) { RotateLocal(matrix, CVector3(0.0f, 1.0f, 0.0f), angle); }
static inline void RotateZ(CMatrix &matrix, float angle) { RotateLocal(matrix, CVector3(0.0f, 0.0f, 1.0f), angle); }

void CCamera::Pitch(float angle) {
    RotateX(localToWorld, -angle);
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::Roll(float angle) {
    RotateY(localToWorld, -angle);
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::Yaw(float angle) {
    RotateZ(localToWorld, -angle);
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::Orthonormalize() {
    localToWorld.Orthonormalize();
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::SetPerspective(float horizontalHalfAngle, float verticalHalfAngle) {
    projectionX = tanf(horizontalHalfAngle);
    projectionY = tanf(verticalHalfAngle);
    cameraToClipValid = 0;
    worldToClipValid = 0;
    perspective = 1;
    field_160 = 1;
}

void CCamera::SetOrthographic(float x, float y) {
    projectionX = x;
    projectionY = y;
    cameraToClipValid = 0;
    worldToClipValid = 0;
    perspective = 0;
    field_160 = 1;
}

float CCamera::GetHFOV() const { return 2.0f * atanf(projectionX); }

float CCamera::GetVFOV() const { return 2.0f * atanf(projectionY); }

extern "C" double fabs(double);

// Projection retains clip-space w. CVector3 assignment would reset the
// temporary's fourth word to one and leave the destination's unchanged.
struct ClipPoint {
    float x, y, z, w;
    ClipPoint() {}
    ClipPoint(const ClipPoint &p) : x(p.x), y(p.y), z(p.z), w(p.w) {}
    ClipPoint operator=(const ClipPoint &p) {
        x = p.x;
        y = p.y;
        z = p.z;
        w = p.w;
        return *this;
    }
};

static inline void ProjectPoint(ClipPoint &out, const CVector3 &p, const CMatrix &m) {
    out.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    out.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    out.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out.w = p.x * m.row[0].w + p.y * m.row[1].w + p.z * m.row[2].w + m.row[3].w;
}

static inline void ClearPoint(float *out) {
    out[0] = 0.0f;
    out[1] = 0.0f;
}

int CCamera::IsPointVisible(const CVector3 &point, CDrawContext &context) const {
    if (!worldToClipValid)
        const_cast<CCamera *>(this)->UpdateWorldToClip();
    ClipPoint p;
    ClipPoint transformed;
    ProjectPoint(transformed, point, worldToClip);
    p = transformed;
    float limit = (float)fabs(p.w);
    unsigned int code = p.x > limit;
    if (!(p.x >= -limit))
        code |= 2;
    if (!(p.y <= limit))
        code |= 4;
    if (!(p.y >= -limit))
        code |= 8;
    if (!(p.z <= limit))
        code |= 16;
    if (!(p.z >= -limit))
        code |= 32;
    context.clipFlags = code & 63;
    context.screenLow[0] = 0.0f;
    context.screenLow[1] = 0.0f;
    ClearPoint(context.screenHigh);
    return !context.clipFlags;
}

static inline float DotComponents(const CVector3 &a, const CVector3 &b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}

void CCamera::UpdateWorldToCamera() {
    CVector3 right = localToWorld.GetRight();
    CVector3 front = localToWorld.GetFront();
    CVector3 up = localToWorld.GetUp();
    CVector3 position = localToWorld.GetPos();
    // Retain the observed component view and temporary-vector lifetimes.
    const float *rightComponents = Vector3Components(right);
    worldToCamera.SetRight(CVector3(rightComponents[0], up.x, front.x));
    worldToCamera.SetFront(CVector3(rightComponents[1], up.y, front.y));
    worldToCamera.SetUp(CVector3(rightComponents[2], up.z, front.z));
    CVector3 translation;
    translation.Set(-DotComponents(right, position), -DotComponents(up, position), -DotComponents(front, position));
    worldToCamera.SetPos(translation);
    worldToCameraValid = 1;
}

void CCamera::UpdateCameraToClip() {
    if (perspective)
        cameraToClip.Perspective(projectionX, projectionY, nearClip, farClip * 100.0f);
    else
        cameraToClip.Orthographic(projectionX, projectionY, nearClip, farClip);
    cameraToClipValid = 1;
}

// Descriptive inline helper; preserves the original row-by-row store order.
static inline void Multiply(CMatrix &out, const CMatrix &a, const CMatrix &b) {
    out.row[0].x = a.row[0].x * b.row[0].x + a.row[0].y * b.row[1].x + a.row[0].z * b.row[2].x + a.row[0].w * b.row[3].x;
    out.row[0].y = a.row[0].x * b.row[0].y + a.row[0].y * b.row[1].y + a.row[0].z * b.row[2].y + a.row[0].w * b.row[3].y;
    out.row[0].z = a.row[0].x * b.row[0].z + a.row[0].y * b.row[1].z + a.row[0].z * b.row[2].z + a.row[0].w * b.row[3].z;
    out.row[0].w = a.row[0].x * b.row[0].w + a.row[0].y * b.row[1].w + a.row[0].z * b.row[2].w + a.row[0].w * b.row[3].w;
    out.row[1].x = a.row[1].x * b.row[0].x + a.row[1].y * b.row[1].x + a.row[1].z * b.row[2].x + a.row[1].w * b.row[3].x;
    out.row[1].y = a.row[1].x * b.row[0].y + a.row[1].y * b.row[1].y + a.row[1].z * b.row[2].y + a.row[1].w * b.row[3].y;
    out.row[1].z = a.row[1].x * b.row[0].z + a.row[1].y * b.row[1].z + a.row[1].z * b.row[2].z + a.row[1].w * b.row[3].z;
    out.row[1].w = a.row[1].x * b.row[0].w + a.row[1].y * b.row[1].w + a.row[1].z * b.row[2].w + a.row[1].w * b.row[3].w;
    out.row[2].x = a.row[2].x * b.row[0].x + a.row[2].y * b.row[1].x + a.row[2].z * b.row[2].x + a.row[2].w * b.row[3].x;
    out.row[2].y = a.row[2].x * b.row[0].y + a.row[2].y * b.row[1].y + a.row[2].z * b.row[2].y + a.row[2].w * b.row[3].y;
    out.row[2].z = a.row[2].x * b.row[0].z + a.row[2].y * b.row[1].z + a.row[2].z * b.row[2].z + a.row[2].w * b.row[3].z;
    out.row[2].w = a.row[2].x * b.row[0].w + a.row[2].y * b.row[1].w + a.row[2].z * b.row[2].w + a.row[2].w * b.row[3].w;
    out.row[3].x = a.row[3].x * b.row[0].x + a.row[3].y * b.row[1].x + a.row[3].z * b.row[2].x + a.row[3].w * b.row[3].x;
    out.row[3].y = a.row[3].x * b.row[0].y + a.row[3].y * b.row[1].y + a.row[3].z * b.row[2].y + a.row[3].w * b.row[3].y;
    out.row[3].z = a.row[3].x * b.row[0].z + a.row[3].y * b.row[1].z + a.row[3].z * b.row[2].z + a.row[3].w * b.row[3].z;
    out.row[3].w = a.row[3].x * b.row[0].w + a.row[3].y * b.row[1].w + a.row[3].z * b.row[2].w + a.row[3].w * b.row[3].w;
}

void CCamera::UpdateWorldToClip() {
    if (!cameraToClipValid) UpdateCameraToClip();
    Multiply(worldToClip, worldToCamera, cameraToClip);
    frustum.Transform(localToWorld);
    worldToClipValid = 1;
}

static inline void Normalize(CVector3 &v, bool xy = false) {
    float length = sqrtf(xy ? v.x * v.x + v.y * v.y : v.x * v.x + v.y * v.y + v.z * v.z);
    if (length != 0.0f) {
        float inverse = 1.0f / length;
        v.x *= inverse;
        v.y *= inverse;
        v.z *= inverse;
    }
}

void CFrustum::Set(const CCamera &camera, CScreen &, CViewport &) {
    // Preserve the unordered branch in the projection comparison.
    float limit = !(camera.projectionX <= camera.projectionY) ? camera.projectionX : camera.projectionY;
    planes[0].normal.Set(0.0f, -1.0f, 0.0f);
    planes[0].distance = -camera.nearClip;
    planes[1].normal.Set(0.0f, 1.0f, 0.0f);
    planes[1].distance = camera.farClip;
    planes[2].normal.Set(-1.0f, -limit, 0.0f);
    Normalize(planes[2].normal, true);
    planes[2].distance = 0.0f;
    planes[3].normal.Set(1.0f, -limit, 0.0f);
    Normalize(planes[3].normal, true);
    planes[3].distance = 0.0f;
    planes[4].normal.Set(0.0f, -limit, 1.0f);
    Normalize(planes[4].normal);
    planes[4].distance = 0.0f;
    planes[5].normal.Set(0.0f, -limit, -1.0f);
    Normalize(planes[5].normal);
    planes[5].distance = 0.0f;
    // The outer planes use the signed screen dimensions and the 2047.9375 limit.
    float x = camera.projectionX * 2.0f * 2047.9375f / (int)CScreen::m_sWidth;
    float y = camera.projectionY * 2.0f * 2047.9375f / CScreen::m_sHeight;
    planes[6].normal.Set(-1.0f, -x, 0.0f);
    Normalize(planes[6].normal, true);
    planes[6].distance = 0.0f;
    planes[7].normal.Set(1.0f, -x, 0.0f);
    Normalize(planes[7].normal, true);
    planes[7].distance = 0.0f;
    planes[8].normal.Set(0.0f, -y, 1.0f);
    Normalize(planes[8].normal);
    planes[8].distance = 0.0f;
    planes[9].normal.Set(0.0f, -y, -1.0f);
    Normalize(planes[9].normal);
    planes[9].distance = 0.0f;
}

void CFrustum::Transform(const CMatrix &matrix) {
    for (int i = 0; i < 10; ++i) {
        planes[i].Transform(matrix);
        Normalize(planes[i].normal);
    }
}
