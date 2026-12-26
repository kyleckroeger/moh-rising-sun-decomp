// AI-assisted reconstruction from GR8E69 projectilebullet.cpp: bullets that fly straight, and their tracers. See docs/Bullets.md.
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "CRC.h"
#include "Bullet.h"
#include "BulletFactory.h"
#include "DrawContext.h"
#include "EAGLDraw.h"
#include "Fiber.h"
#include "PlayerObject.h"
#include "SpriteDraw.h"
#include "Volume.h"

void *TLT_LoadFileNormal(const char *, int *, int);
void DebugMsg(const char *, ...);
extern "C" float sqrtf(float);
float MathFunRandomReal(float, float);
extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;
extern int g_NumPlayers;

// The gaps the original leaves before the first two show their alignment; 16 is inferred.
static EAGL::Colour g_TracerColor __attribute__((aligned(16))) = EAGL::Colour(255, 255, 255, 255);
static EAGL::DrawTextured *g_pTracerRenderer __attribute__((aligned(16)));
static CScreen *g_pScreen;

CProjectileBullet::CProjectileBullet() { bulletKind = 1; }
CProjectileBullet::~CProjectileBullet() {}

void CProjectileBullet::InitClass(CScreen *screen) {
    g_pScreen = screen;
    g_pTracerRenderer = new EAGL::DrawTextured;
    g_pTracerRenderer->Init();
    EAGL::GeoPrimState *state = g_pTracerRenderer->GetState();
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    state->SetAlphaBlendMode(EAGL::ABM_ADD);
    state->SetDepthTestMethod(EAGL::DTM_LEQUAL);
    state->SetAlphaCompareValue(0);
    state->SetAlphaTestMethod((EAGL::AlphaTestMethod)7);
    state->extension.SetZWritesEnable(false);

    int size = 0;
    ShapeFile *file = (ShapeFile *)TLT_LoadFileNormal("data\\tracer.gsh", &size, 0);
    if (file) {
        static EAGL::TAR tar((SHAPE *)((char *)file + (int)file->first));
        tar.SetClampMode(EAGL::CM_CLAMP);
        g_pTracerRenderer->SetTexture(&tar);
    }
}

void CProjectileBullet::ShutdownClass() {
    g_pScreen = 0;
    g_pTracerRenderer->~DrawTextured();
    g_pTracerRenderer = 0;
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f) v *= 1.0f / length;
}
static inline void SetCross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    out.x = r.x;
    out.y = r.y;
    out.z = r.z;
}
void CProjectileBullet::Init(EProjectileBulletTypes type_, ProjectileBulletProperties_struct *properties_,
                             const CVector3 &start, const CVector3 &direction, float speed_, EClsnId id, float,
                             ISceneNode *firedBy, bool keep) {
    CBullet::Init(keep);
    if (keep && owner) g_scene.IncludeCollision(*owner.operator->(), *this);
    type = type_;
    properties = properties_;
    field_b0 = properties_->lifeFrames;
    speed = speed_ * properties_->weight;
    float seconds = properties_->lifeSeconds;
    collisionTime = -1.0f;
    life = seconds;
    field_100 = MathFunRandomReal(0.0f, 0.5f);
    position = start;
    prevPosition = start;
    collisionId = id;
    owner.Assign(firedBy);
    excluded.Assign(0);
    flags.hitPending = 0;
    flags.hit = 0;
    flags.shutDown = 0;
    if (type_ == 30) flags.drawForward = 1;
    else flags.drawForward = 0;
    trail = 0;
    localToWorld.BuildTrans(start);
    CVector3 front(direction);
    CVector3 right, up;
    const CVector3 &n = front;
    float length = sqrtf(front.LengthSquared());
    if (length != 0.0f) front *= 1.0f / length;
    if (!(__builtin_fabs(n.z) >= __builtin_fabs(n.x))) {
        up.Set(0.0f, 0.0f, 1.0f);
        SetCross(right, front, up);
        SetCross(up, right, front);
    } else {
        if (!(front.y >= 0.0f)) right.Set(-1.0f, 0.0f, 0.0f);
        else right.Set(1.0f, 0.0f, 0.0f);
        SetCross(up, right, front);
        SetCross(right, front, up);
    }
    localToWorld.SetFront(front);
    localToWorld.SetRight(right);
    localToWorld.SetUp(up);
    if (!keep) g_scene.Add(*this, 0);
    localVolume.Set(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, 0.0f));
    CPlayerObject *player = g_scene.GetPlayer(0);
    worldVolume.CVolFiber::TransformedCopy(localVolume, localToWorld);
    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
        for (int i = 0; i < g_NumPlayers; i++) {
            player = g_scene.GetPlayer(i);
            ISceneNode *body = &player->hearing;
            if (keep) g_scene.IncludeCollision(*this, *body);
            IVolume *volume = (IVolume *)body->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
            CCollision collision;
            if (volume->TestCollision(worldVolume, collision, false) != 1) g_scene.ExcludeCollision(*this, *body, -1);
        }
    } else {
        ISceneNode *body = &player->hearing;
        if (keep) g_scene.IncludeCollision(*this, *body);
        IVolume *volume = (IVolume *)body->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CCollision collision;
        if (volume->TestCollision(worldVolume, collision, false) != 1) g_scene.ExcludeCollision(*this, *body, -1);
    }
}

void CProjectileBullet::MarkForDestruction(int delay) {
    ISubject::MarkForDestruction(delay);
    flags.hitPending = 1;
    g_scene.Remove(*this);
    if (trail) {
        trail->DeActivate();
        trail = 0;
    }
}
void CProjectileBullet::Destroy() { g_pBulletFactory->DestroyBullet(this); }
void CProjectileBullet::Shutdown() {
    flags.shutDown = 1;
    CBullet::Shutdown();
}
void CProjectileBullet::OnCollision(const CCollision &collision) {
    if (!flags.hit) {
        ISceneNode *other = (ISceneNode *)(collision.first != (void *)this ? collision.first : collision.second);
        flags.hitPending = 1;
        other->HandleBulletCollision(this, collision);
        if (flags.hitPending) {
            flags.hit = 1;
            flags.hitPending = 0;
        } else {
            collisionTime = collision.unknown_08;
        }
    }
}

static inline void SetScaled(CVector3 &r, const CVector3 &v, float s) { r.x = v.x * s; r.y = v.y * s; r.z = v.z * s; }
static inline void SetSum(CVector3 &r, const CVector3 &a, const CVector3 &b) { r.x = a.x + b.x; r.y = a.y + b.y; r.z = a.z + b.z; }
void CProjectileBullet::BeginUpdate(float dt) {
    if (flags.hit) return;
    if (collisionTime != -1.0f) {
        life += dt - collisionTime;
        collisionTime = -1.0f;
    }
    life -= dt;
    position = localToWorld.GetPos();
    prevPosition = position;
    field_b4 = 3.4028235e+38f;
    if (!(field_b0 <= 0.0f)) {
        field_b0 -= dt;
        if (!(field_b0 >= 0.0f)) field_b0 = 0.0f;
    }
}
void CProjectileBullet::AttemptUpdate(float dt) {
    if (flags.hit) return;
    field_b4 = 3.4028235e+38f;
    float step = speed * dt;
    CVector3 offset;
    SetScaled(offset, localToWorld.GetFront(), step);
    CVector3 next;
    SetSum(next, position, offset);
    localToWorld.SetPos(next);
    CVector3 start(0.0f, -step, 0.0f);
    localVolume.Set(start, CVector3(0.0f, 0.0f, 0.0f));
    worldVolume.CVolFiber::TransformedCopy(localVolume, localToWorld);
    CVector3 low, high;
    worldVolume.CVolFiber::GetExtents(low, high);
    extentMinX->value = low.x;
    extentMinY->value = low.y;
    extentMaxX->value = high.x;
    extentMaxY->value = high.y;
}
void CProjectileBullet::CommitUpdate() {
    if (flags.hit) {
        if (!flags.hitPending) {
            flags.hitPending = 1;
            return;
        }
    }
    if (field_b0 <= 0.0f || flags.hitPending) {
        ((ISubject *)this)->MarkForDestruction(1);
    } else {
        position = localToWorld.GetPos();
    }
}
static inline float Dot(const CVector3 &a, const CVector3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
void CProjectileBullet::Penetrate(const CCollision &collision) {
    const CVector3 &normal = *(const CVector3 *)collision.contacts;
    const float eps = 0.0001f;
    CVector3 dir;
    GetForward(dir);
    float dot = Dot(dir, normal);
    if (!((float)__builtin_fabs(dot) <= eps)) {
        dir *= eps / (float)__builtin_fabs(dot);
    } else if (!(dot <= 0.0f)) {
        SetScaled(dir, normal, eps);
    } else {
        SetScaled(dir, normal, -0.0001f);
    }
    CVector3 next;
    SetSum(next, localToWorld.GetPos(), dir);
    localToWorld.SetPos(next);
    flags.hitPending = 0;
}

EClsnId CProjectileBullet::GetCollisionId() const { return collisionId; }

// A view's camera matrix at +0x50.
struct DrawView {
    unsigned char unknown_0[0x50];
    CMatrix matrix;
};
static inline void SetDiff(CVector3 &r, const CVector3 &a, const CVector3 &b) { r.x = a.x - b.x; r.y = a.y - b.y; r.z = a.z - b.z; }
void CProjectileBullet::Draw(CDrawContext &context) {
    if (properties->width == 0.0f) return;
    int shutDown = flags.shutDown;
    if (shutDown) return;
    if (!(life <= 0.0f) && !flags.hitPending) return;
    DrawCommand command;
    CVector3 offset;
    SetDiff(offset, localToWorld.GetPos(), ((DrawView *)context.sceneCamera)->matrix.GetPos());
    command.sortKey = (int)offset.LengthSquared();
    command.secondKey = shutDown;
    command.execute = ExecuteDraw;
    command.parameters[0] = this;
    context.AddCommand((ERenderBins)9, command);
}

static inline void Scale(CVector3 &r, const CVector3 &a, float k) {
    r.x = a.x * k;
    r.y = a.y * k;
    r.z = a.z * k;
}
struct TracerPoint { COORD3 pos; float w; };
struct TracerUV { COORD2 uv; float z, w; };

static inline void Copy(TracerPoint &c, const CVector3 &v) {
    c.w = 1.0f;
    c.pos.x = v.x;
    c.pos.y = v.y;
    c.pos.z = v.z;
}
// Descriptive helper: one strip vertex per corner.
static inline void AddVertices(const TracerPoint *points, const EAGL::Colour &color, const TracerUV *coords) {
    g_pTracerRenderer->AddVertex(points[0].pos, color, coords[0].uv);
    g_pTracerRenderer->AddVertex(points[1].pos, color, coords[1].uv);
    g_pTracerRenderer->AddVertex(points[2].pos, color, coords[2].uv);
    g_pTracerRenderer->AddVertex(points[3].pos, color, coords[3].uv);
}

void CProjectileBullet::ExecuteDraw(CDrawContext &context, void **params) {
    CProjectileBullet *bullet = (CProjectileBullet *)params[0];
    CVector3 forward;
    CVector3 right, dir, start, end;
    if (!bullet || !context.sceneCamera || bullet->properties->width == 0.0f)
        return;
    ((ISceneNode *)context.sceneCamera)->GetForward(forward);
    CVolFiber *fiber = &bullet->worldVolume;
    start = fiber->GetStart();
    end = fiber->GetEnd();
    SetDiff(dir, end, start);
    if (bullet->flags.drawForward) {
        start.Set(end.x, end.y, end.z);
        end += dir;
    }
    float length = sqrtf(dir.LengthSquared());
    if (length < 0.01f)
        return;
    dir *= 1.0f / length;
    float span = bullet->speed * 0.8f;
    float offset = span * bullet->field_100;
    float distance, begin;
    if (!(span + offset >= length)) {
        distance = span;
        begin = offset;
    } else {
        distance = length * (1.0f - bullet->field_100);
        begin = length * bullet->field_100;
    }
    CVector3 shift;
    Scale(shift, dir, begin);
    CVector3 along;
    Scale(along, dir, distance);
    start += shift;
    SetSum(end, start, along);
    SetCross(right, forward, dir);
    if (!(right.LengthSquared() <= 0.001f)) {
        Normalize(right);
    } else {
        CVector3 up;
        ((ISceneNode *)context.sceneCamera)->GetUpward(up);
        SetCross(right, dir, up);
    }
    float width = bullet->properties->width * 0.15f;
    CVector3 depth;
    SetCross(depth, right, dir);
    Normalize(depth);
    right *= width;
    depth *= width * 0.25f;

    // The original leaves a four-byte gap to align this array; 16 is inferred.
    static CVector3 v[4] __attribute__((aligned(16)));
    static TracerPoint c[4];
    SetSum(v[0], start, right);
    v[0] -= depth;
    SetDiff(v[1], start, right);
    v[1] -= depth;
    SetSum(v[2], end, right);
    v[2] += depth;
    SetDiff(v[3], end, right);
    v[3] += depth;
    Copy(c[0], v[0]);
    Copy(c[1], v[1]);
    Copy(c[2], v[2]);
    Copy(c[3], v[3]);
    TracerUV uv[4] = {
        { {0, 0}, 1, 1 }, { {0, 1}, 1, 1 }, { {1, 0}, 1, 1 }, { {1, 1}, 1, 1 }
    };
    g_pTracerRenderer->Begin(EAGL::PRIMITIVE_TRIANGLE_STRIP);
    AddVertices(c, g_TracerColor, uv);
    g_pTracerRenderer->End();
    g_pTracerRenderer->InternalFlush();
}

int CProjectileBullet::IsVisible(CDrawContext &context) const { return worldVolume.CVolFiber::TestVisibility(context); }

int CProjectileBullet::GetScriptBulletType() const {
    switch (type) {
    case 5:
    case 7:
        return 0;
    case 10:
        return 12;
    case 11:
    case 12:
        return 13;
    case 13:
        return 11;
    case 15:
    case 16:
        return 5;
    case 18:
    case 20:
        return 6;
    case 21:
    case 22:
        return 1;
    case 23:
    case 24:
        return 20;
    case 28:
    case 29:
    case 33:
        return 2;
    case 19:
    case 27:
        return 17;
    case 34:
        return 27;
    case 14:
        return 28;
    case 6:
        return 29;
    case 26:
        return 30;
    case 25:
        return 31;
    default:
        DebugMsg("WARNING: Unknown proj bullet type in GetScriptBulletType.  Type %d\n", type);
    case 8:
    case 9:
        return 4;
    }
}

void CProjectileBullet::SetExclusionPair(ISceneNode *) {}

void CProjectileBullet::GetVelocity(CVector3 &value) {
    CVector3 direction(localToWorld.GetFront());
    const CVector3 &front = direction;
    float scale = speed;
    value.x = front.x * scale;
    value.y = front.y * scale;
    value.z = front.z * scale;
}

void CProjectileBullet::SetDamage(float damage) { properties->damage = damage; }
