// AI-assisted partial reconstruction from GR8E69. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "AIBot.h"
#include "AnimatedVolume.h"
#include "SceneObjects.h"

// Keep the original floating-point pool aligned around SetStrafeTarget.
// The three included routines are already independent, linked context.
#include "../../src/ai/BotGrenadeReady.cpp"
#include "../../src/ai/BotStrafeEnemy.cpp"

int MathFunRandomSign();
bool ClipLineToBorderEdge(CAreaPathNode *, CVector3 &, CVector3 &, CAreaPathNode **);

static inline void Scale(CVector3 &out, const CVector3 &v, float t) {
    out.x = v.x * t;
    out.y = v.y * t;
    out.z = v.z * t;
}

static inline void Extend(CVector3 &out, const CVector3 &origin, const CVector3 &direction, float distance) {
    Scale(out, direction, distance);
    out += origin;
}

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

void CBotObject::SetStrafeTarget() {
    static float MinFwd = 1.0f;
    static float MaxFwd = 7.0f;
    static float MinSide = 1.0f;
    static float MaxSide = 8.0f;
    SetMoveState((eBotMoveState)2);
    float range = weapons[currentWeaponIndex].GetIdealRange(&character);
    float error = enemyInView->distance - range;
    CVector3 origin(aiObject->position);
    CVector3 target(enemyInView->position);
    CVector3 forward, right;
    ((ISceneNode *)this)->GetForward(forward);
    ((ISceneNode *)this)->GetRightward(right);
    CVector3 step;
    float sign = MathFunRandomSign();
    float ahead = MathFunRandomReal(MinFwd, MaxFwd);
    if (!(error >= 0.0f))
        ahead = -ahead;
    float side = MathFunRandomReal(MinSide, MaxSide) * sign;
    for (int i = 0; i < 4; ++i) {
        CVector3 lateral;
        Scale(lateral, right, side);
        Extend(step, lateral, forward, ahead);
        CVector3 end;
        Add(end, origin, step);
        int valid = 1;
        CAreaPathNode *node;
        if (ClipLineToBorderEdge((CAreaPathNode *)GetCurrentPathNode(), origin, end, &node) &&
            AIPathFinding::IsPointOnNetwork(end))
            valid = origin.DistanceSquaredXY(end) >= 1.0f;
        if (valid && !::IsPointVisible(end, target))
            valid = 0;
        if (valid) {
            CalcAStarPath(end, 0);
            break;
        }
        if (i == 0)
            side = -side;
        else if (i == 1)
            side = 0.0f;
        else if (i == 2)
            ahead = -ahead;
        else
            CalcAStarPath(end, 0);
    }
}

void CBotObject::Init() {
    ((CSoldierObject *)this)->Init();
    CAnimatedVolume *volume = (CAnimatedVolume *)localVolumeType1;
    volume->radius = 1.2f;
    CVector3 center(0.0f, 0.0f, 0.9f);
    volume->center = center;
    volume->unknown_30 = (CAnimObject *)this;
    ((CAnimObject *)this)->animatedVolume = volume;
}
#include "../../src/ai/BotInitAI.cpp"
#endif
