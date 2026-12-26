// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original AIPlayerObject.cpp; the status-variable meanings and
// member names are descriptive.
#include "AIDoodad.h"
#include "AIFilterGlobal.h"
#include "CameraShake.h"
extern int g_bCoopMultiplayer;
extern int g_bInMultiplayerMode;
#include "ScriptTimers.h"

void CAIPlayerObject::UpdateFromGameObject(IMovingSceneNode *node) {
    CAIObject::UpdateFromGameObject(node);
    health = *(float *)((char *)filter->bsgo + 20);
}

void CAIPlayerObject::PreUpdate() {
    UpdateFromGameObject((IMovingSceneNode *)GetSceneNode());
    CAIObject::PreUpdate();
}

void CAIPlayerObject::Update(float dt) {
    CAIObject::Update(dt);
    UpdateStatus();
    if (!(g_aigAIFilterGlobalObject.time <= nextFieldOfViewCheck)) {
        for (CAIObject *other = CAIObject::GetGlobalListStart(); other; other = other->nextGlobal) {
            if (other != this && other->IsObjectInFieldOfView(*this, 5.0f, 180.0f)) {
                BSObject *targetScript = targeting.GetTargetScript();
                BSObjectTriggerEvent(other->filter->scriptObject, 218, targetScript, 0, 0);
            }
        }
        nextFieldOfViewCheck = g_aigAIFilterGlobalObject.time + 0.2f;
        if (!g_bInMultiplayerMode || g_bCoopMultiplayer)
            areaPathFinding.UpdateOffAStarPosition();
    }
    if (!g_bInMultiplayerMode || g_bCoopMultiplayer) {
        CCoverpointBehavior::UpdateCoverpointsOutOfArea(GetSceneNode());
        AIPathFinding::UpdateAStarNodesOutOfArea();
    }
}

void CAIPlayerObject::Init() {
    CAIObject::Init();
    SetInitialStatus();
}

void CAIPlayerObject::SetInitialStatus() {
    SetAIStatusVar((aistatus_var)0, (int)(15.0f * (health / maxHealth) + 0.999));
    SetAIStatusVar((aistatus_var)1, unknown599);
    SetAIStatusVar((aistatus_var)2, 4);
    SetAIStatusVar((aistatus_var)3, 1);
    SetAIStatusVar((aistatus_var)4, team);
    SetAIStatusVar((aistatus_var)6, 0);
}

void CAIPlayerObject::UpdateStatus() {
    SetAIStatusVar((aistatus_var)0, (int)(15.0f * (health / maxHealth) + 0.999));
    SetAIStatusVar((aistatus_var)2, 4);
    SetAIStatusVar((aistatus_var)3, 1);
}

bool CAIPlayerObject::IsCrouching() const {
    return g_scene.GetPlayer(0)->IsPlayerCrouching();
}

ISceneNode *CAIPlayerObject::GetSceneNode() { return playerNode; }

void CAIPlayerObject::GetLookDirection(CVector3 &forward, CVector3 &position) {
    playerNode->GetForward(forward);
    playerNode->GetPosition(position);
}

void *CAIPlayerObject::AsAIPlayerObject() { return this; }

int CAIPlayerObject::IsPlayer() const { return 1; }
