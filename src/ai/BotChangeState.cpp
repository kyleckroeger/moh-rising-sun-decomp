// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include <stdio.h>

extern char *s_pszStateName[];
extern unsigned int s_nSCText[];
extern char szStateChangeText[][7][128];
void DebugMsg(const char *, ...);

void CBotObject::ChangeState(eBotState state, char *reason) {
    static int bBotDebugText = 0;
    if (bBotDebugText)
        DebugMsg("%s: %s : ->%s\n", s_pszStateName[fireBlockState], reason, s_pszStateName[state]);

    ++s_nSCText[botId];
    if (s_nSCText[botId] > 2)
        s_nSCText[botId] = 0;
    sprintf(szStateChangeText[s_nSCText[botId]][botId], "%s: \t%s : ->%s",
            s_pszStateName[fireBlockState], reason, s_pszStateName[state]);

    if (stateExits[fireBlockState])
        (this->*stateExits[fireBlockState])();
    fireBlockState = state;
    if (stateEntries[state])
        (this->*stateEntries[state])();
    campStartTime = GetClock();
}
