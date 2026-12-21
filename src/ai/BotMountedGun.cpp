// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "MathFun.h"

#include "SceneObjects.h"
#include "ScriptRuntime.h"
#include "MatrixProduct.h"
#include "PlayerMatrixInit.h"
extern "C" float sqrtf(float);
extern "C" float atan2f(float, float);
extern float LookToSoundTime;
extern float g_ftMinAimDist;
float MathFunRandomRealSigned(float, float);

static const char shot[] __attribute__((section(".rodata.shot"), aligned(4))) = "Shot by out-of-view enemy\n";
static const char bored[] __attribute__((section(".rodata.bored"), aligned(4))) = "Bored of waiting\n";
static const char grenadeNearby[] __attribute__((section(".rodata.grenade"), aligned(4))) = "Grenade in range!\n";

static const char cone[] __attribute__((section(".rodata.cone"), aligned(4))) = "Enemy outside firecone\n";
static const char low[] __attribute__((section(".rodata.low"), aligned(4))) = "Low Health!";

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline float Wrap(float turn) {
    float low = -3.14159265f;
    float high = 3.14159265f;
    if (!(turn <= high)) {
        do {
            turn -= 6.28318531f;
        } while (turn > high);
    }
    if (!(turn >= low)) {
        do {
            turn += 6.28318531f;
        } while (turn < low);
    }
    return turn;
}

int CBotObject::BS_UseMMG() {
    static float MG_AimHeight = 0.8f;
    static float MMGLead = 4.0f;
    static float MMG_Aim_Factor = 0.01f;
    MMG_Info *mmg = g_BotMan.GetMMG(mmgIndex);
    IMovingSceneNode *gun = (IMovingSceneNode *)mmg->gun;
    bool look = false, heard = false, outside = false;
    float z = position.z;
    position = mmg->position;
    position.z = z;
    BSObject *script = (BSObject *)gun->GetScriptObject();
    CVector3 origin;
    script->nativeObject->GetPosition(origin);

    float yaw = 0.0f, pitch = 0.0f;
    if (EnemyInView()) {
        CVector3 target = enemyInView->position;
        CVector3 lead = enemyInView->displacement;
        lead *= MMGLead;
        target += lead;
        target.z += MG_AimHeight;
        CVector3 aim = target;
        float offset = aimOffset;
        CVector3 right;
        ((ISceneNode *)this)->GetRightward(right);
        float distance = enemyInView->distance;
        if (!(distance >= g_ftMinAimDist))
            distance = g_ftMinAimDist;
        right *= offset * MMG_Aim_Factor * distance;
        aim += right;
        aiObject->targeting.SetLastSeenTargetPosition(aim);
        CVector3 dir;
        Subtract(dir, target, mmg->position);
        yaw = atan2f(-dir.x, dir.y);
        pitch = atan2f(dir.z, sqrtf(dir.LengthSquared()));
        if (!TeammateInLOF(false))
            fireMMG = 1;
        look = true;
    } else if (!(GetClock() >= soundTime + LookToSoundTime)) {
        CVector3 dir;
        Subtract(dir, soundPosition, mmg->position);
        yaw = atan2f(-dir.x, dir.y);
        look = true;
        heard = true;
    } else if (!(GetClock() <= nextLookTime)) {
        look = true;
        float elapsed = -1.0f;
        if (enemyInView && enemyInView->lastSeenTime != -1.0f)
            elapsed = GetClock() - enemyInView->lastSeenTime;
        if (elapsed != -1.0f && !(MathFunRandomReal(0.0f, elapsed) >= 2.0f)) {
            CVector3 dir;
            Subtract(dir, enemyInView->position, mmg->position);
            yaw = atan2f(-dir.x, dir.y);
        } else {
            yaw = mmg->angleZ + MathFunRandomRealSigned(-mmg->horizontalLimit * 0.5f, mmg->horizontalLimit * 0.5f);
        }
        nextLookTime = GetClock() + MathFunRandomReal(1.0f, 4.0f);
    }

    if (look) {
        float turn = Wrap(yaw - mmg->angleZ);
        float lift = Wrap(pitch - mmg->angleY);
        if (!(turn <= mmg->horizontalLimit)) {
            yaw = mmg->angleZ + mmg->horizontalLimit;
            outside = true;
        } else if (!(turn >= -mmg->horizontalLimit)) {
            yaw = mmg->angleZ - mmg->horizontalLimit;
            outside = true;
        }
        if (!(lift <= mmg->verticalLimit)) {
            pitch = mmg->angleY + mmg->verticalLimit;
            outside = true;
        } else if (!(lift >= -mmg->verticalLimit)) {
            pitch = mmg->angleY - mmg->verticalLimit;
            outside = true;
        }
        CVector3 dir(0.0f, 10.0f, 0.0f);
        dir.RotateAboutX(pitch);
        dir.RotateAboutZ(yaw);
        CVector3 point;
        Add(point, mmg->position, dir);
        SetLookTarget(point);
    }

    CMatrix worldStorage;
    CMatrix &world = InitMatrix(worldStorage);
    CMatrix x;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CMatrix zRotation;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    x.BuildRotX(pitch);
    zRotation.BuildRotZ(((CAnimObject *)this)->yaw);
    MultiplyRows(worldStorage.row, x, zRotation);
    world.SetPos(origin);
    gun->SetTMLocalToWorld(world);
    if (WithinGrenadeBlastRadius()) {
        ChangeState((eBotState)2, (char *)grenadeNearby);
        return 0;
    }
    if (outside && (EnemyInView() || heard)) {
        ChangeState((eBotState)2, (char *)cone);
        return 0;
    }
    if (BoredOfWaiting()) {
        ChangeState((eBotState)1, (char *)bored);
        return 0;
    }
    if (eventCount && !EnemyInView()) {
        ChangeState((eBotState)2, (char *)shot);
        return 0;
    }
    float threshold = reactionTime + 25.0f;
    float hp = GetHealthPercent();
    if (!(hp >= threshold) && !(hp >= 50.0f)) {
        ChangeState((eBotState)2, (char *)low);
        return 0;
    }
    return 1;
}
