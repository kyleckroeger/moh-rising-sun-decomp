// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "MatrixInit.h"
#include "ScriptTimers.h"
void DebugMsg(const char *, ...);
int FindBotRespawn(CBotObject *, CMatrix &);

static const char respawned[] __attribute__((section(".rodata.respawned"), aligned(4))) =
    "Bot %d respawned at ( %.1f, %.1f , %.1f )\n";

struct RespawnEvent {
    unsigned int unknown00;
    float damage;
    unsigned char unknown08[24];
};

static inline CAIAreaPathFinding &Path(CAIObject *ai) { return ai->areaPathFinding; }

// Descriptive helper.
static inline void SetPosition(CAIObject *ai, const CVector3 &p) { ai->physics.position = p; }

int CBotObject::Respawn() {
    CMatrix transform;
    InitMatrix(transform);
    if (FindBotRespawn(this, transform)) {
    position = transform.GetPos();
    matrix.SetPos(position);
    static RespawnEvent Info;
    Info.damage = 0.0f;
    BSObjectTriggerEvent(scriptObject, 40, &Info, 0, false);
    SetPosition(aiObject, transform.GetPos());
    Path(aiObject).positionValid = 0;
    Path(aiObject).startNode = 0;
    Path(aiObject).currentNode = 0;
    Path(aiObject).StopAStarPathWalk();
    DebugMsg(respawned, botId, transform.GetPos().x, transform.GetPos().y, transform.GetPos().z);
    return 1;
    }
    DebugMsg("Waiting for free Respawn point!\n");
    return 0;
}
