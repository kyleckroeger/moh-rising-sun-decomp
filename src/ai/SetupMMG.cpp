// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "ScriptRuntime.h"
#include "TriggerObject.h"
#include "MathFun.h"

int SearchForClosestMachineGun(ISceneNode *, float);

static inline void Negate(CVector3 &out, const CVector3 &v) {
    out.x = -v.x;
    out.y = -v.y;
    out.z = -v.z;
}

void CBotMan::SetupMMG(int index, CStaticObject *object, BSObject *script) {
    static float MGOffset = -1.5f;
    MMG_Info &info = mmgs[index];
    info.gun = object;
    TriggerObject *source = script->nativeObject;
    // The spelling of the first key comes from the game.
    info.verticalLimit = MathFunClamp(source->GetFloat("MaxVerticleAngle"), 0.0f, 45.0f) * 0.017453294f;
    info.horizontalLimit = MathFunClamp(source->GetFloat("MaxHorizontalAngle"), 0.0f, 45.0f) * 0.017453294f;

    CMatrix rotation;
    CMatrix *m = &rotation;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    source->GetRotationMatrix(*m);
    float x, y, z;
    m->ToEulerXYZ(x, y, z);
    info.angleZ = z;
    info.angleY = y;
    CVector3 right = m->GetRight();
    right.z = 0.0f;
    info.firstAxis = right;
    info.firstAxis.RotateAboutZ(info.horizontalLimit);
    Negate(info.secondAxis, right);
    info.secondAxis.RotateAboutZ(-info.horizontalLimit);

    ISceneNode *node = (ISceneNode *)object;
    CVector3 forward;
    node->GetForward(forward);
    CVector3 offset(forward);
    offset *= MGOffset;
    node->GetPosition(info.position);
    info.position += offset;
    int closest = SearchForClosestMachineGun(node, 10.0f);
    if (closest >= 0) {
        info.trigger = g_pMGTriggerObject[closest].sourceTrigger;
    } else {
        info.trigger = 0;
        DebugMsg("MMG StandPoint missing?\n");
    }
}
