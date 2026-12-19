// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "ScriptTimers.h"
#include "ScriptStartup.h"
#include "TriggerObject.h"
#include "ObjCreate.h"
#include "ObjCreateFields.h"
#include "GameSettings.h"

extern int g_bInMultiplayerMode;

// The setup address includes four bytes before the selected player slot.
struct PlayerSetupView {
    unsigned char header[4];
    SMPPlayerSlot slot;
};

// Only the first player-specific virtual slot is used here.
class PlayerCreateInterface : public IMovingSceneNode {
  public:
    virtual void SetScript(BSObject *);
};
class CPlayerObject {
  public:
    void InitAI();
};
extern CPlayerObject *g_pPlayers[4];

void *CreatePlayer(TriggerObject *trigger, int index) {
    CPlayerObject *player = g_pPlayers[index];
    PlayerCreateInterface *self = (PlayerCreateInterface *)player;
    BSGO_Player *go = (BSGO_Player *)((char *)player + 0x10e0);
    CMatrix matrix;
    CMatrix *transform = &matrix;
    int zero = 0;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    trigger->GetMatrix(*transform);
    self->SetTMLocalToWorld(*transform);
    go->sceneNode = self;
    go->proximityData[1] = zero;
    go->proximityData[0] = zero;
    go->proximityData[3] = zero;
    go->proximityData[2] = zero;
    if (g_bInMultiplayerMode) {
        char *setup = (char *)g_GameSettings.profile->unknown_3201c;
        setup += self->GetPlayerIndex() * sizeof(SMPPlayerSlot);
        go->scriptData.hitPoints = ((PlayerSetupView *)setup)->slot.data.maxHealth;
    } else
        go->scriptData.hitPoints = trigger->GetInt((char *)hitPoints);
    CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData.scriptState);
    self->SetScript(go->script);
    if (g_bInMultiplayerMode)
        BSObjectTriggerEvent(go->script, 41, 0, 0, true);
    else
        BSObjectTriggerEvent(go->script, 41, 0, 0, false);
    player->InitAI();
    return go;
}
