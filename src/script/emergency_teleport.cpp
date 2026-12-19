// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "SceneNode.h"
#include "SceneObjects.h"
#include "AISplinePath.h"

void FixTeleportLocation(CVector3 &);

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

static inline void Raise(CVector3 &v) { v.z += 10.0f; }

void BIFunc_EmergencyTeleportToPlayer(int **stack, void *object) {
    ISceneNode *player = (ISceneNode *)g_scene.GetPlayer(0);
    CVector3 position;
    player->GetPosition(position);
    Raise(position);
    CVector3 forward, right;
    player->GetForward(forward);
    forward *= 2.0f;
    player->GetRightward(right);
    right *= 2.0f;
    CVector3 point;
    Subtract(point, position, forward);
    FixTeleportLocation(point);
    if (!AIPathFinding::IsPointOnNetwork(point)) {
        Subtract(point, position, right);
        FixTeleportLocation(point);
        if (!AIPathFinding::IsPointOnNetwork(point)) {
            Add(point, position, right);
            FixTeleportLocation(point);
            if (!AIPathFinding::IsPointOnNetwork(point)) {
                Add(point, position, forward);
                FixTeleportLocation(point);
                if (!AIPathFinding::IsPointOnNetwork(point))
                    point = position;
            }
        }
    }
    ISceneNode *node = (ISceneNode *)object;
    ((CAnimObject *)node->AsSoldierObject())->SetAttached(false);
    ((IMovingSceneNode *)node->AsSoldierObject())->SetPosition(point);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
