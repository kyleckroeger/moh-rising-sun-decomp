// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "profile.h"
#include <vector>
#include "PackageHandlers.h"
#include "GameSettingsViews.h"
#include "AIBot.h"
#include <string.h>
#include <stdio.h>
#include "GameSettings.h"
#include "PauseMenu.h"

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
        int i = 0;
        _STL::vector<Player> rows;
        Player teams[2];
        memset(teams, 0, sizeof(teams));
        rows.reserve(g_NumPlayers + g_NumBotsCreated);
        // +0x14 is the insertion index for a row and the player count for a team.
        row.unknown_14 = 0;
        for (; i < g_NumPlayers; ++i) {
            IMovingSceneNode *actor = (IMovingSceneNode *)g_scene.GetPlayer(i);
            SDMStats &stats = g_GameSettings.profile->dmStats[actor->GetPlayerIndex()];
            strcpy(row.name, actor->GetName());
            row.side = actor->GetTeam();
            teams[row.side].deaths += row.deaths = stats.deaths;
            teams[row.side].frags += row.frags = stats.score;
            teams[row.side].teamKills += row.teamKills = stats.teamKills;
            ++teams[row.side].unknown_14;
            rows.push_back(row);
            ++row.unknown_14;
        }
        for (i = 0; i < g_NumBotsCreated; ++i) {
            IMovingSceneNode *actor = (IMovingSceneNode *)g_BotMan.bots[i];
            SDMStats &stats = g_GameSettings.profile->dmStats[actor->GetPlayerIndex()];
            strcpy(row.name, actor->GetName());
            row.side = actor->GetTeam();
            teams[row.side].deaths += row.deaths = stats.deaths;
            teams[row.side].frags += row.frags = stats.score;
            teams[row.side].teamKills += row.teamKills = stats.teamKills;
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

void HandlerLeaderboard::fillNumString(const char *name, int value, bool total) {
    char buffer[64];
    if (total) sprintf(buffer, "/%d", value);
    else sprintf(buffer, "%3d", value);
    SetObjectString(package, name, buffer);
}
void HandlerLeaderboard::fillNumGroupString(FEGroup *group, const char *name, int value, bool total) {
    char buffer[64];
    if (total) sprintf(buffer, "/%d", value);
    else sprintf(buffer, "%3d", value);
    SetGroupString(group, name, buffer);
}

void HandlerLeaderboard::drawPlayerData(int index, const Player *player) {
    char field[32];
    ++index;
    sprintf(field, "Bar %d", index);
    SetScript(package, field, "Show");
    sprintf(field, "Player %d Group", index);
    SetScript(package, field, "Show");
    sprintf(field, "Player%d", index);
    SetObjectString(package, field, player->name);
    sprintf(field, "Kills %d", index);
    fillNumString(field, player->frags, false);
    sprintf(field, "Deaths %d", index);
    fillNumString(field, player->deaths, false);
    sprintf(field, "Max %d", index);
    if (g_GameSettings.profile->players[0].scoreLimit)
        fillNumString(field, g_GameSettings.profile->players[0].scoreLimit, true);
    else SetObjectString(package, field, "");
    switch (mode) {
    case 0:
        sprintf(field, "%s%d", player->side ? "IconJap" : "IconAllied", index);
        SetScript(package, field, "Show");
        break;
    case 1:
    case 2:
        sprintf(field, "Team Kills %d", index);
        fillNumString(field, player->teamKills, false);
        SetScript(package, field, "Show");
        break;
    }
}

void HandlerLeaderboard::drawTeamTotals(int team, int place, const Player *player) {
    char field[32];
    char script[32];
    sprintf(field, "Team %d Group", team);
    sprintf(script, "%d Leader", place);
    SetScript(package, field, script);
    sprintf(field, "Team %d Group", team);
    FEGroup *group = (FEGroup *)package->FindObjectByName(field);
    if (group) {
        fillNumGroupString(group, "Team Frags", player->frags, false);
        fillNumGroupString(group, "Team Deaths", player->deaths, false);
        if (g_GameSettings.profile->players[0].scoreLimit)
            fillNumGroupString(group, "Team Frags Max", g_GameSettings.profile->players[0].scoreLimit, true);
        else SetGroupString(group, "Team Frags Max", "");
        fillNumGroupString(group, "Team Kills", player->teamKills, false);
    }
}
