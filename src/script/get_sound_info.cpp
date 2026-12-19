// Codex-assisted adaptation from Frontline src/game/bsbifunc.cpp (CC0).
// See docs/research/frontline-scripts.md for GR8E69 differences.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneObjects.h"
#include "TriggerObject.h"
#include "CameraShake.h"
#include "Weapon.h"
#include "GameSettings.h"

unsigned short GetAzimuth(const CVector3 &, const CPlayerObject *);
extern "C" float sqrtf(float);

void BIFunc_GetSoundInfo(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int info = *(*stack - (count - 1));
    int source = *(*stack - (count - 2));
    int result = 0;
    CWeapon *weapon = 0;
    CVector3 position;
    switch (source) {
    case 0: {
        CPlayerObject *player = (CPlayerObject *)g_pBSObject->gameObject->GetSceneNode();
        ((ISceneNode *)player)->GetPosition(position);
        weapon = player->GetCurrentWeapon();
        break;
    }
    case 2: {
        CSoldierObject *soldier = (CSoldierObject *)g_pBSObject->gameObject->GetSceneNode();
        ((ISceneNode *)soldier)->GetPosition(position);
        weapon = soldier->weapons[soldier->currentWeaponSlot];
        break;
    }
    case 5:
        g_pBSObject->gameObject->GetSceneNode()->GetPosition(position);
        break;
    case 1:
        g_pBSObject->nativeObject->GetPosition(position);
        break;
    }
    switch (info) {
    case 0:
        result = GetAzimuth(position, g_scene.GetPlayer(0));
        break;
    case 1: {
        CVector3 listener;
        ((ISceneNode *)g_scene.GetPlayer(0))->GetPosition(listener);
        position -= listener;
        result = (int)sqrtf(position.LengthSquared());
        break;
    }
    case 2:
        result = weapon->GetWeaponSoundType();
        break;
    case 3: {
        CStaticObject *object = g_pBSObject->gameObject->GetSceneNode()->AsStaticObject();
        int mission = g_GameSettings.profile->saveData.mission;
        if (mission == 4 && g_GameSettings.profile->saveData.level == 2) {
            if (object->pathState > 1) {
                result = (int)((object->pathSpeed + 0.16f) * (220.0f / (object->pathField104 + 0.16f)));
                break;
            }
        } else if (object->pathState > 1) {
            result = (int)(object->pathSpeed * (220.0f / object->pathField104));
            break;
        }
        // The scale at +0x90 has no established field name.
        result = (int)(sqrtf(object->velocity.LengthSquared()) * 220.0f * *(float *)object->unknown_90);
        break;
    }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}
