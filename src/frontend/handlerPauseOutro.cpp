// AI-assisted GR8E69 reconstruction. See docs/research/frontend-save-handlers.md.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "FEImage.h"
#include "PackageHandlers.h"
#include "SaveGamePopups.h"
#include "GameSettingsViews.h"
#include <string.h>
#include <stdio.h>
#include "GameSettings.h"
#include "PauseMenu.h"

static inline int *GetFlags(ShellManager *manager) {
    return manager->unknown_3bf8;
}

static inline int GetPlayerFlag(ShellManager *manager, int player) {
    return manager->unknown_3bf8[player];
}

static inline void SetQuitFlag(bool quit) {
    g_GameSettings.profile->saveData.quitFlag = quit;
}

static inline void ClearOutro() {
    g_PauseScreen.unknown_4 = 0;
    g_Shell.unknown_3bf8[1] = 0;
    g_Shell.unknown_3bf8[0] = 0;
}

static inline void LoadShellLevel() {
    g_GameSettings.SetPrevMissionAndLevel(g_GameSettings.profile->saveData.mission,
                                          g_GameSettings.profile->saveData.level);
    g_GameSettings.CalculateCumulativeStats();
    g_GameSettings.SetNextMissionAndLevel(1, 16, 0);
    ClearOutro();
}

int HandlerPauseOutro::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    HandleSaveGameEvent(event, object);
    if (event == FEHashUpper("Setup Menu")) {
        int level = g_GameSettings.profile->saveData.level;
        int mission = g_GameSettings.profile->saveData.mission;
        if (g_PauseScreen.inMenu) g_PauseScreen.inMenu = 0;
        if (mission == 1 && level == 9) {
            SetScript(package, "Continue button", "Hide");
            DisableButton(package, "Continue button");
        } else if (mission == 5 && level == 8) {
            SetScript(package, "Coop Continue Game", "Hide");
            DisableButton(package, "Coop Continue Game");
        } else {
            SetScript(package, "Coop Continue Game", "Init");
            EnableButton(package, "Coop Continue Game");
        }
        SetScript(package, "Letters button", "Hide");
        DisableButton(package, "Letters button");
    } else if (event == FEHashUpper("Game Load Shell Level")) {
        LoadShellLevel();
    } else if (event == FEHashUpper("Game Load Next Level")) {
        g_GameSettings.CalculateCumulativeStats();
        g_GameSettings.SetNextMissionAndLevel(g_GameSettings.nextMission, g_GameSettings.nextLevel, 0);
        ClearOutro();
    } else if (event == FEHashUpper("Game Play Historical Movie")) {
        int level = g_GameSettings.profile->saveData.level;
        int mission = g_GameSettings.profile->saveData.mission;
        bool skip = false;
        if (mission == 5) {
            int *flags = GetFlags(&g_Shell);
            if (flags[0] || flags[1]) skip = true;
        }
        if ((mission == 1 || mission == 5) && level != 1 && !skip)
            g_PauseScreen.PlayHistoricalMovie();
    } else if (event == FEHashUpper("Game Play Letters Movie")) {
        int level = g_GameSettings.profile->saveData.level;
        int mission = g_GameSettings.profile->saveData.mission;
        if ((mission == 1 || mission == 5) && level != 1)
            g_PauseScreen.PlayLettersMovie();
    } else if (event == FEHashUpper("MP Replay")) {
        g_PauseScreen.MPRestartLevel();
        ClearOutro();
    } else if (event == FEHashUpper("MP Exit To MP")) {
        SetQuitFlag(false);
        LoadShellLevel();
    } else if (event == FEHashUpper("MP Exit to Main")) {
        SetQuitFlag(true);
        LoadShellLevel();
    } else if (event == FEHashUpper("Save and Continue Pressed")) {
        if (!g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].saveNamed)
            engine->QueueMessage(FEHashUpper("Push Virtual Keyboard"), 0, package, (FEObject *)-4, 0);
        else {
            g_GameSettings.CalculateCumulativeStats();
            g_PauseScreen.BeginSaving();
            engine->QueueMessage(FEHashUpper("Enable_All_Inputs"), 0, package, 0, 0);
            engine->QueuePackageSwitch("SaveProfile.fng", package);
        }
    } else if (event == FEHashUpper("Game Push Keyboard")) {
        int background = CSaveGamePopup::IsBackgroundEnabled();
        CSaveGamePopup::EnableBackground();
        CSaveGameKeyboardPopup::Instance()->CreateName();
        if (!background) CSaveGamePopup::DisableBackground();
        if (!g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].saveNamed) {
            engine->QueueMessage(FEHashUpper("Enable_All_Inputs"), 0, package, 0, 0);
            engine->QueueMessage(FEHashUpper("Show DPad LR"), 0, package, 0, 0);
            engine->QueueMessage(FEHashUpper("Show X button"), 0, package, 0, 0);
            engine->QueueMessage(FEHashUpper("Show Tri button"), 0, package, 0, 0);
        } else engine->QueueMessage(FEHashUpper("Begin Save"), 0, package, (FEObject *)-4, 0);
    } else if (event == FEHashUpper("Exit Outro"))
        g_PauseScreen.unknown_4 = 0;
    return 0;
}

int HandlerPauseOutroCoop::HandleEvent(unsigned int event, FEObject *object, unsigned long param) {
    static unsigned int SAVE_P1 = FEHashUpper("Save Profile 1");
    static unsigned int SAVE_P2 = FEHashUpper("Save Profile 2");
    if (event == SAVE_P1 || event == SAVE_P2) {
        int player = event == SAVE_P1 ? 0 : 1;
        g_Shell.coopPausePlayer = player;
        g_GameSettings.CalculateCumulativeStats();
        g_PauseScreen.BeginSaving();
        engine->QueueMessage(FEHashUpper("Enable_All_Inputs"), 0, package, 0, 0);
        engine->QueuePackageSwitch("SaveProfile.fng", package);
    } else if (event == FEHashUpper("Setup Coop Menu")) {
        int level = g_GameSettings.profile->saveData.level;
        int mission = g_GameSettings.profile->saveData.mission;
        if (g_PauseScreen.inMenu) g_PauseScreen.inMenu = 0;
        if (mission == 5 && level == 8) {
            SetScript(package, "Coop Continue Game", "Hide");
            DisableButton(package, "Coop Continue Game");
        } else {
            SetScript(package, "Coop Continue Game", "Init");
            EnableButton(package, "Coop Continue Game");
        }
        FEWideString *label;
        if (GetPlayerFlag(&g_Shell, 0) && GetPlayerFlag(&g_Shell, 1)) {
            int lang = GetCurrentLanguage();
            label = g_Shell.localizer->GetString("COOP_ENDOFLEVEL_CONTINUE", lang);
        } else if (GetPlayerFlag(&g_Shell, 0)) {
            int lang = GetCurrentLanguage();
            label = g_Shell.localizer->GetString("COOP_ENDOFLEVEL_CONTINUE_P2", lang);
        } else if (GetPlayerFlag(&g_Shell, 1)) {
            int lang = GetCurrentLanguage();
            label = g_Shell.localizer->GetString("COOP_ENDOFLEVEL_CONTINUE_P1", lang);
        } else {
            int lang = GetCurrentLanguage();
            label = g_Shell.localizer->GetString("CONTINUE_WITHOUT_SAVING", lang);
        }
        if (label) SetObjectString(package, "Coop Continue Game", label);
        SetScript(package, "Letters button", "Hide");
        DisableButton(package, "Letters button");
    } else {
        HandlerPauseOutro::HandleEvent(event, object, param);
    }
    return 0;
}

// The original also includes the game object headers only here: their strings follow the outro handlers'.
#include "DwiContainers.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "AIBot.h"
#include <vector>
#include <algorithm>

extern int g_NumBotsCreated;
// Leaderboard order: the leading team first (unless -1), then most kills, fewest deaths, fewest team kills.
struct SortByTeamAndScore {
    int leadingTeam;
    bool operator()(const HandlerLeaderboard::Player &a, const HandlerLeaderboard::Player &b) const {
        if (leadingTeam >= 0 && a.side != b.side)
            return a.side == leadingTeam;
        if (a.frags != b.frags)
            return a.frags > b.frags;
        if (a.deaths != b.deaths)
            return a.deaths < b.deaths;
        if (a.teamKills != b.teamKills)
            return a.teamKills < b.teamKills;
        return a.unknown_14 < b.unknown_14;
    }
};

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
