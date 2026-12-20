// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "GameSettingsViews.h"
#include "PauseMenu.h"
#include <string.h>
#include <stdio.h>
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
struct ShowLabel { char name[8]; };
static const ShowLabel show __attribute__((section(".rodata.show"))) = {"Show"};
static const char leader[12] __attribute__((section(".rodata.leader"))) = "%d Leader";
static const char bar[8] __attribute__((section(".rodata.bar"))) = "Bar %d";

void HandlerLeaderboard::drawPlayerData(int index, const Player *player) {
    char field[32];
    ++index;
    sprintf(field, bar, index);
    SetScript(package, field, show.name);
    sprintf(field, "Player %d Group", index);
    SetScript(package, field, show.name);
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
        SetScript(package, field, show.name);
        break;
    case 1:
    case 2:
        sprintf(field, "Team Kills %d", index);
        fillNumString(field, player->teamKills, false);
        SetScript(package, field, show.name);
        break;
    }
}

void HandlerLeaderboard::drawTeamTotals(int team, int place, const Player *player) {
    char field[32];
    char script[32];
    sprintf(field, "Team %d Group", team);
    sprintf(script, leader, place);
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
