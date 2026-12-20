// AI-assisted partial reconstruction from GR8E69. See docs/SceneObjects.md.
#if defined(DECOMP_COMPARE)
#include "SceneObjects.h"
#include "SpriteDraw.h"
#include "Camera.h"
#include "DrawContext.h"
extern int g_bInMultiplayerMode, g_bMPEndLevel;
extern CSprite *g_pAlliedIcon, *g_pJapaneseIcon;
extern EAGL::DrawTextured eagl_draw_tex;
extern "C" float sqrtf(float);

// Local statics and guards in the original Soldier_object.cpp.
extern CVector3 drawOffset __asm__("drawOffset.9004");
extern int offsetReady __asm__("_.tmp_0.9005");
extern CVector3 up __asm__("up.9008");
extern int upReady __asm__("_.tmp_1.9009");

static inline void InitVector(CVector3 &v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 1.0f;
}

static inline void Difference(CVector3 &delta, const CVector3 &position, const CVector3 &camera) {
    delta.Set(position.x - camera.x, position.y - camera.y, position.z - camera.z);
}

static inline void Cross(CVector3 &right, const CVector3 &front, const CVector3 &up) {
    CVector3 result(front.y * up.z - front.z * up.y,
                    front.z * up.x - front.x * up.z,
                    front.x * up.y - front.y * up.x);
    right.Set(result.x, result.y, result.z);
}

void CSoldierObject::DrawTeamFlag(CDrawContext &context, void **parameters) {
    static const COORD4 pos[] = {
        {-0.3f, 0.0f, 0.3f, 1.0f}, {0.3f, 0.0f, 0.3f, 1.0f},
        {0.3f, 0.0f, 0.0f, 1.0f}, {-0.3f, 0.0f, 0.0f, 1.0f}
    };
    static const COORD4 tex[] = {
        {0.0f, 0.0f, 1.0f, 1.0f}, {0.97f, 0.0f, 1.0f, 1.0f},
        {0.97f, 0.97f, 1.0f, 1.0f}, {0.0f, 0.97f, 1.0f, 1.0f}
    };
    const float opaque = 255.0f, clear = 0.0f;
    const float farLimit = 8.0f, nearLimit = 1.5f;
    const float projectionScale = 1.428148f;
    if (!offsetReady) {
        InitVector(drawOffset, 0.0f, 0.0f, 1.8f);
        offsetReady = 1;
    }
    if (!g_bInMultiplayerMode || g_bMPEndLevel)
        return;
    CSoldierObject *soldier = (CSoldierObject *)parameters[0];
    CSprite *icon = 0;
    if (soldier->flagTeam > -1)
        icon = soldier->flagTeam == 0 ? g_pAlliedIcon : g_pJapaneseIcon;
    if (!icon)
        return;
    CMatrix matrix;
    CMatrix &world = matrix;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    world.GetSlot(0);
    CVector3 position = ((CMatrix *)parameters[1])->GetPos();
    CVector3 delta;
    Difference(delta, position, context.sceneCamera->localToWorld.GetPos());
    float distance = sqrtf(delta.LengthSquared()) * (context.sceneCamera->projectionX * projectionScale);
    float alpha;
    if (!(distance <= farLimit))
        alpha = opaque;
    else if (!(distance >= nearLimit))
        alpha = clear;
    else
        alpha = distance * 39.23077f + (-58.84616f);
    if (alpha <= 0.0f)
        return;
    EAGL::Colour storage;
    EAGL::Colour &colour = storage;
    colour.packed = 0xffffff00 | (int)alpha;
    matrix.SetPos(position);
    CVector3 front = context.sceneCamera->localToWorld.GetFront();
    if (!upReady) {
        InitVector(up, 0.0f, 0.0f, 1.0f);
        upReady = 1;
    }
    front.x = -front.x;
    front.y = -front.y;
    front.z = -front.z;
    CVector3 right;
    Cross(right, front, up);
    float length = sqrtf(right.LengthSquared());
    if (length != 0.0f)
        right *= 1.0f / length;
    matrix.SetFront(front);
    EAGL::DrawTextured &draw = eagl_draw_tex;
    matrix.SetRight(right);
    matrix.SetUp(up);
    matrix.PreTranslate(drawOffset);
    draw.SetTexture(icon->texture);
    draw.SetModelMatrix((const MATRIX4 &)matrix);
    draw.Begin(EAGL::PRIMITIVE_TRIANGLE_STRIP);
    const COORD4 *positions = pos;
    const COORD4 *texcoords = tex;
    draw.AddVertex((const COORD3 &)positions[0], colour, (const COORD2 &)texcoords[0]);
    draw.AddVertex((const COORD3 &)positions[1], colour, (const COORD2 &)texcoords[1]);
    draw.AddVertex((const COORD3 &)positions[3], colour, (const COORD2 &)texcoords[3]);
    draw.AddVertex((const COORD3 &)positions[2], colour, (const COORD2 &)texcoords[2]);
    draw.End();
    draw.InternalFlush();
}
#endif
