// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#include "FEString.h"
#include "FEGroup.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "Shell.h"
#include "GameSettings.h"
#include "CardHandle.h"

extern CardHandle g_hMemoryCard;
void HandlerCoop4WaySplit::GotoNextScreen() {
    engine->QueuePackageSwitch("CoopTwoPlayerCampaign.fng", package);
}

static inline void ClearPlayerBits(unsigned char &bits) { unsigned char players = 15; bits &= ~players; }
static inline void SetQuadrantUsed(ShellManager *shell, int quadrant, int used) { shell->quadrantUsed[quadrant] = used; }
int HandlerCoop4WaySplit::Init(const char *) {
    g_Shell.inCoop = 1;
    ClearPlayerBits(shell->unknown_18a2[0]);
    ClearPlayerBits(shell->unknown_18a2[1]);
    ClearPlayerBits(shell->coopJoinBits);
    ClearPlayerBits(shell->mpPlayerCount);
    g_GameSettings.profile->mpSetup.playerCount = 2;
    shell->coopJoinBits |= 3;
    g_inputMgr.controllerChecksEnabled = 1;
    g_Shell.unknown_3bc8 = 0;
    playerCount = g_GameSettings.profile->mpSetup.playerCount;
    HandlerMPProfile::m_lastProfile = 0;
    engine->QueuePackagePush("MPJoin.fng", package, 0xaf);
    engine->QueuePackagePush("MPJoin.fng", package, 0xb0);
    g_Shell.ResetCoopJoinInfo(-1);
    SetQuadrantUsed(shell, 0, 0);
    SetQuadrantUsed(shell, 1, 0);
    g_hMemoryCard->OnEnterInteractiveMode(); return 0;
}
