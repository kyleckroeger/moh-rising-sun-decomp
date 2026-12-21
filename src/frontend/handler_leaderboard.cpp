// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#ifdef DECOMP_COMPARE
#include "profile.h"
#include <vector>
#include "PackageHandlers.h"
#include "GameSettingsViews.h"
#include "AIBot.h"
#include <string.h>
#include <stdio.h>

extern int g_NumBotsCreated;
struct SortByTeamAndScore {
    int leadingTeam;
};
namespace _STL {
template <class Iterator, class Compare> void sort(Iterator, Iterator, Compare);
}

int HandlerLeaderboard::HandleEvent(unsigned int event, FEObject *, unsigned long mask) {
    SMPSetup *setup = MPSetup();
    if (setup->teams)
        mode = setup->friendlyFire ? 2 : 1;
    else
        mode = 0;
    if (event == FEHashUpper("Draw Leaderboard")) {
        char bar[32], script[32];
        Player row;
        _STL::vector<Player> rows;
        Player teams[2];
        memset(teams, 0, sizeof(teams));
        rows.reserve(g_NumPlayers + g_NumBotsCreated);
        // +0x14 is the insertion index for a row and the player count for a team.
        row.unknown_14 = 0;
        for (int i = 0; i < g_NumPlayers; ++i) {
            IMovingSceneNode *actor = (IMovingSceneNode *)g_scene.GetPlayer(i);
            SDMStats &stats = g_GameSettings.profile->dmStats[actor->GetPlayerIndex()];
            strcpy(row.name, actor->GetName());
            row.side = actor->GetTeam();
            row.deaths = stats.deaths;
            teams[row.side].deaths += row.deaths;
            row.frags = stats.score;
            teams[row.side].frags += row.frags;
            row.teamKills = stats.teamKills;
            teams[row.side].teamKills += row.teamKills;
            ++teams[row.side].unknown_14;
            rows.push_back(row);
            ++row.unknown_14;
        }
        for (int bot = 0; bot < g_NumBotsCreated; ++bot) {
            IMovingSceneNode *actor = (IMovingSceneNode *)g_BotMan.bots[bot];
            SDMStats &stats = g_GameSettings.profile->dmStats[actor->GetPlayerIndex()];
            strcpy(row.name, actor->GetName());
            row.side = actor->GetTeam();
            row.deaths = stats.deaths;
            teams[row.side].deaths += row.deaths;
            row.frags = stats.score;
            teams[row.side].frags += row.frags;
            row.teamKills = stats.teamKills;
            teams[row.side].teamKills += row.teamKills;
            ++teams[row.side].unknown_14;
            rows.push_back(row);
            ++row.unknown_14;
        }
        int line = 0;
        if (setup->teams) {
            int leader = teams[0].frags < teams[1].frags;
            if (!teams[leader].unknown_14)
                leader ^= 1;
            SortByTeamAndScore order = {leader};
            _STL::sort(rows.begin(), rows.end(), order);
            int other = leader ^ 1;
            SetScript(package, "TeamFrag", "Show");
            drawTeamTotals(leader, 0, &teams[leader]);
            if (teams[other].unknown_14) {
                drawTeamTotals(other, teams[leader].unknown_14, &teams[other]);
                int count = teams[leader].unknown_14;
                sprintf(script, "%d Leader", count);
                SetScript(package, "Team 2 Gray", script);
                sprintf(bar, "Bar %d", count + 1);
                SetScript(package, bar, "Show");
            }
            int current = leader;
            for (Player *player = rows.begin(); player != rows.end(); ++player) {
                if (current != player->side) {
                    current = player->side;
                    ++line;
                }
                drawPlayerData(line++, player);
            }
            sprintf(bar, "Bar %d", line);
            SetScript(package, bar, "Last");
        } else {
            SortByTeamAndScore order = {-1};
            _STL::sort(rows.begin(), rows.end(), order);
            for (Player *player = rows.begin(); player != rows.end(); ++player)
                drawPlayerData(line++, player);
            sprintf(bar, "Bar %d", line);
            SetScript(package, bar, "Last");
        }
    } else if (event == FEHashUpper("Open Leaderboard")) {
        g_Shell.PlayShellSound((EShellSoundType)11);
        if (setup->teams)
            engine->QueuePackagePush("MPLeaderboardOverlayTeam.fng", package, mask);
        else
            engine->QueuePackagePush("MPLeaderboardOverlay.fng", package, mask);
    }
    return 0;
}
#endif
