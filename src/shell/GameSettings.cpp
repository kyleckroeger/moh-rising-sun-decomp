// GameSettings.cpp: CGameSettings, the settings singleton. This part has the multiplayer scores, finished levels, weapons
// carried between levels, cheats, medals, level statistics, controller and sound options, and restoring a save.
// The string pool at the head of the original file has a " " that nothing in the game uses, and a function the original
// linker dropped left "Typewriter" and 0.0f in the middle. Several strings are also shared across the file ("game",
// "DEFAULT" and CRC.h's label), so it stays in parts: GameSettingsReset.cpp, gamesettings_cmoviesettings.cpp, this file,
// GameSettingsSave.cpp, settings_sku.cpp, GameSettingsUnlocks.cpp, gamesettings_getprofilescrcvalue.cpp,
// gamesettings_getprofileindexfromplayerid.cpp and profile_total_reset.cpp, in the original order.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md and docs/research/frontend-popup-list.md.
#include "GameSettingsViews.h"
#include <stdio.h>
#include <string.h>
#include "Shell.h"
#include "PlayerObject.h"
#include "SceneNode.h"
#include "Objectives.h"
#include "ScriptFog.h"
#include "TriggerObject.h"
#include "SoundAmbience.h"

// Like DebugMsg, this discards its arguments.
inline void iDebugMsg(const char *, ...) {}
void DebugMsg(const char *, ...);
extern int g_bMPEndLevel;
extern KEYMAP g_keymap[64];
extern KEYMAP g_config_keymap[4][64];
// A resource record holding a counted list of compartment IDs.
struct CompartmentListEntry { int unknown_0; unsigned int count; int ids[1]; };

void CGameSettings::Add_MPPlayerKilled(IMovingSceneNode *killer, IMovingSceneNode *victim) {
    if (g_bMPEndLevel) return;
    int killerTeam = killer->GetTeam();
    int victimTeam = victim->GetTeam();
    int killerIndex = killer->GetPlayerIndex();
    int victimIndex = victim->GetPlayerIndex();
    DebugMsg("Team %d killed Team %d \n", killerTeam, victimTeam);
    if (g_bTeamDM) {
        if (killerTeam == victimTeam) {
            profile->dmStats[killerIndex].teamKills++;
            profile->dmStats[killerIndex].score--;
            profile->teamScore[killerTeam]--;
            profile->dmStats[victimIndex].deaths++;
        } else {
            profile->dmStats[killerIndex].score++;
            profile->teamScore[killerTeam]++;
            profile->dmStats[killerIndex].kills++;
            profile->dmStats[victimIndex].deaths++;
        }
    } else if (killer->GetPlayerIndex() == victim->GetPlayerIndex()) {
        profile->dmStats[killerIndex].score--;
        profile->dmStats[killerIndex].deaths++;
    } else {
        profile->dmStats[killerIndex].score++;
        profile->dmStats[killerIndex].kills++;
        profile->dmStats[victimIndex].deaths++;
    }
    int score;
    if (g_bTeamDM) score = profile->teamScore[killerTeam];
    else score = profile->dmStats[killerIndex].score;
    int limit = profile->players[0].scoreLimit;
    if (limit && limit <= score) g_bMPEndLevel = 1;
}
void CGameSettings::InitializeFinishedLevelData(int player) {
    for (int p = 0; p < 4; p++) {
        memset(profile->profiles[profile->profileIndex[player]].levelData, 0, sizeof(SPlayerLevelData));
        int i;
        SPlayerProfile &record = profile->profiles[profile->profileIndex[player]];
        for (i = 0; i < 11; i++) {
            record.levelData[i].health = 0.0f;
            record.levelData[i].finished = 0;
            record.levelData[i].mission = 1;
            record.levelData[i].level = i + 1;
        }
        for (i = 0; i < 11; i++) {
            record.levelData[i + 11].finished = 0;
            record.levelData[i + 11].mission = 5;
            record.levelData[i + 11].level = i + 1;
            record.levelData[i + 11].health = 0.0f;
        }
    }
}

void CGameSettings::SetPlayersFinishedLevelSuccessfully(int mission, int level) {
    int index = PlayerLevelDataIndex(mission, level);
    profile->profiles[profile->profileIndex[0]].levelData[index].finished = 1;
}
void CGameSettings::SetPlayersFinishedLevelHealth(int mission, int level, float health) {
    int index = PlayerLevelDataIndex(mission, level);
    profile->profiles[profile->profileIndex[0]].levelData[index].health = health;
}
void CGameSettings::SetCurrentHealth(float health, int player) { profile->saveData.health[player] = health; }
float CGameSettings::GetCurrentHealth(int player) const { return profile->saveData.health[player]; }
void CGameSettings::SetCurrentAmmo(int weaponId, unsigned int a, unsigned int b, int player) {
    for (int i = 0; i < 8; i++) {
        int id = profile->saveData.ammo[player][i].weaponId;
        if (id == weaponId || id == 0) {
            profile->saveData.ammo[player][i].weaponId = weaponId;
            profile->saveData.ammo[player][i].ammoA = a;
            profile->saveData.ammo[player][i].ammoB = b;
            return;
        }
    }
}
void CGameSettings::SetCurrentWeapon(CWeapon *weapon, int player) {
    int id = 0;
    if (weapon) id = *(int *)((char *)weapon + 776);
    profile->saveData.currentWeapon[player] = id;
}
int CGameSettings::GetCurrentWeapon(int &id, int player) {
    id = profile->saveData.currentWeapon[player];
    if (id) return 1;
    return 0;
}
void CGameSettings::GetCurrentAmmo(int weaponId, unsigned int &a, unsigned int &b, int player) const {
    b = 0;
    a = 0;
    for (int i = 0; i < 8; i++) {
        if (profile->saveData.ammo[player][i].weaponId == weaponId) {
            a = profile->saveData.ammo[player][i].ammoA;
            b = profile->saveData.ammo[player][i].ammoB;
            return;
        }
    }
}

void CGameSettings::SetIfCurrentWeaponSelectable(int weaponId, bool selectable, int player) {
    for (int i = 0; i < 8; ++i) {
        if (profile->saveData.ammo[player][i].weaponId == weaponId) {
            profile->saveData.ammo[player][i].selectable = selectable;
            break;
        }
    }
}

int CGameSettings::GetIfCurrentWeaponSelectable(int weaponId, int player) const {
    for (int i = 0; i < 8; i++) {
        if (profile->saveData.ammo[player][i].weaponId == weaponId) {
            if (profile->saveData.ammo[player][i].selectable) return 1;
            return 0;
        }
    }
    return 0;
}
int CGameSettings::GetPlayersFinishedLevelSuccessfully(int mission, int level) {
    int index = PlayerLevelDataIndex(mission, level);
    return profile->profiles[profile->profileIndex[0]].levelData[index].finished ? 1 : 0;
}

void CGameSettings::ActivateCheatNamed_All() {
    for (int i = 0; i < 11; ++i) {
        int level = i + 1;
        SetPlayersFinishedLevelSuccessfully(1, level);
        UnlockLevel(level, false);
        AddMedal(level);
        profile->profiles[profile->profileIndex[0]].filmCanisters[0] |= 1 << level;
        profile->profiles[profile->profileIndex[0]].filmCanisters[1] |= 1 << level;
    }
    for (int cheat = 12; cheat <= 30; ++cheat) AddCheat(cheat);
}

void CGameSettings::ActivateCheatNamed_Unlock() {
    for (int i = 0; i <= 10; ++i)
        UnlockLevel(i + 1, false);
}

void CGameSettings::ActivateCheatNamed_BeatTheLevel() {
    unsigned char *prevLevel;
    if (IsCoop()) prevLevel = &profile->profiles[profile->profileIndex[0]].coopPrevLevel;
    else prevLevel = &profile->profiles[profile->profileIndex[0]].prevLevel;
    int level = *prevLevel;
    int next = level + 1;
    if (level == 1) {
        UnlockLevel(11, false);
        profile->profiles[profile->profileIndex[0]].filmCanisters[0] |= 2;
        profile->profiles[profile->profileIndex[0]].filmCanisters[1] |= 2;
        AddMedal(1);
        SetNextMissionAndLevel(1, 11, 0);
        *prevLevel = nextLevel;
    } else if (level == 11) {
        UnlockLevel(2, false);
        AddMedal(11);
        SetNextMissionAndLevel(1, 2, 0);
        *prevLevel = nextLevel;
    } else if (level == 9) {
        profile->profiles[profile->profileIndex[0]].filmCanisters[0] |= 512;
        profile->profiles[profile->profileIndex[0]].filmCanisters[1] |= 512;
        AddMedal(9);
        SetNextMissionAndLevel(1, 16, 0);
        *prevLevel = nextLevel;
    } else if (level == 5) {
        UnlockLevel(7, false);
        profile->profiles[profile->profileIndex[0]].filmCanisters[0] |= 32;
        profile->profiles[profile->profileIndex[0]].filmCanisters[1] |= 32;
        AddMedal(5);
        SetNextMissionAndLevel(1, 7, 0);
        *prevLevel = nextLevel;
    } else if (level <= 8) {
        UnlockLevel(next, false);
        int mask = 1 << level;
        profile->profiles[profile->profileIndex[0]].filmCanisters[0] |= mask;
        profile->profiles[profile->profileIndex[0]].filmCanisters[1] |= mask;
        AddMedal(level);
        SetNextMissionAndLevel(1, next, 0);
        *prevLevel = nextLevel;
    }
    if (IsCoop()) profile->profiles[profile->profileIndex[1]].coopPrevLevel = *prevLevel;
}
void CGameSettings::DoBeatTheLevelDuties(int level) {
    unsigned char *prevLevel;
    if (IsCoop()) prevLevel = &profile->profiles[profile->profileIndex[0]].coopPrevLevel;
    else prevLevel = &profile->profiles[profile->profileIndex[0]].prevLevel;
    if (level == 1) {
        UnlockLevel(11, false);
        SetNextMissionAndLevel(1, 11, 0);
        *prevLevel = nextLevel;
    } else if (level == 11) {
        UnlockLevel(2, false);
        SetNextMissionAndLevel(1, 2, 0);
        *prevLevel = nextLevel;
    } else if (level == 9) {
        SetNextMissionAndLevel(1, 16, 0);
        *prevLevel = nextLevel;
    } else if (level == 5) {
        UnlockLevel(7, false);
        SetNextMissionAndLevel(1, 7, 0);
        *prevLevel = nextLevel;
    } else if (level <= 10) {
        UnlockLevel(level + 1, false);
        SetNextMissionAndLevel(1, level + 1, 0);
        *prevLevel = nextLevel;
    }
    if (IsCoop()) profile->profiles[profile->profileIndex[1]].coopPrevLevel = *prevLevel;
    PerformanceStars accuracy, objectives, damage;
    if (CalculatePerformanceRating(accuracy, objectives, damage)) AddMedal(level);
}

void CGameSettings::ActivateCheatNamed_HugeArms() { g_cheats.hugeArms = 1; }

void CGameSettings::AddMedal(int medal) {
    if (IsCoop()) {
        int mask = 1 << medal;
        profile->profiles[profile->profileIndex[0]].coopMedals |= mask;
        if (((profile->profiles[profile->profileIndex[0]].coopMedals ^ 3006) & 3006) == 0) {
            AddCheat(31);
            profile->profiles[profile->profileIndex[0]].coopMedals |= 1024;
        }
        profile->profiles[profile->profileIndex[1]].coopMedals |= mask;
        if (((profile->profiles[profile->profileIndex[1]].coopMedals ^ 3006) & 3006) == 0) {
            AddCheat(31);
            profile->profiles[profile->profileIndex[1]].coopMedals |= 1024;
        }
    } else {
        profile->profiles[profile->profileIndex[0]].medals |= 1 << medal;
        if (((profile->profiles[profile->profileIndex[0]].medals ^ 3006) & 3006) == 0) {
            AddCheat(31);
            profile->profiles[profile->profileIndex[0]].medals |= 1024;
        }
    }
}

void CGameSettings::ResetLevelTimer() { profile->saveData.stats.levelTimer = 0; }
void CGameSettings::UpdateLevelTimer(CPlayerObject *player, unsigned int elapsed) {
    if (((CPlayerTimerView *)player)->timerPaused) return;
    profile->saveData.stats.levelTimer += elapsed;
}

void CGameSettings::CalculateLevelStats() {
    unsigned int i = 0;
    unsigned int best = 0;
    for (; i <= 7; i++) {
        iDebugMsg("Current hit stats for Weapon[ %d ] = %d \n", i, profile->saveData.stats.entries[i].count);
        if (profile->saveData.stats.entries[i].count > best) best = profile->saveData.stats.entries[i].count;
    }
    best = 0;
    for (i = 0; i < 7; i++) {
        if (profile->saveData.stats.shotLocation[i] > best) best = profile->saveData.stats.shotLocation[i];
    }
}
SLevelStatsSummary CGameSettings::GetLevelStats() const {
    SLevelStatsSummary s;
    memset(&s, 0, sizeof s);
    s.bonusObjectives = g_Objectives.GetNumBonusObjectives() ? g_Objectives.GetNumCompletedBonusObjectives() : 11;
    s.objectives = g_Objectives.GetNumCompletedObjectives();
    s.shotsFired = profile->saveData.stats.shotsFired;
    s.hits = profile->saveData.stats.hits;
    s.enemiesKilled = profile->saveData.stats.enemiesKilled;
    s.hitsTaken = profile->saveData.stats.hitsTaken;
    s.shotLocation[0] = profile->saveData.stats.shotLocation[0];
    s.shotLocation[1] = profile->saveData.stats.shotLocation[3];
    s.shotLocation[2] = profile->saveData.stats.shotLocation[6];
    s.shotLocation[3] = profile->saveData.stats.shotLocation[4];
    s.shotLocation[4] = profile->saveData.stats.shotLocation[1];
    s.shotLocation[5] = profile->saveData.stats.shotLocation[5];
    s.shotLocation[6] = profile->saveData.stats.shotLocation[2];
    return s;
}
SLevelStatsSummary CGameSettings::GetTotalStatsForLevel() const {
    SLevelStatsSummary s;
    memset(&s, 0, sizeof s);
    const SPlayerStats *stats;
    int index = g_Shell.selectedLevel - 1;
    if (IsCoop()) stats = &profile->profiles[profile->profileIndex[0]].coopLevelStats[index];
    else stats = &profile->profiles[profile->profileIndex[0]].levelStats[index];
    s.objectives = stats->objectives;
    s.bonusObjectives = stats->bonusObjectives;
    s.shotsFired = stats->shotsFired;
    s.hits = stats->hits;
    s.enemiesKilled = stats->enemiesKilled;
    s.hitsTaken = stats->hitsTaken;
    s.shotLocation[0] = stats->shotLocation[0];
    s.shotLocation[1] = stats->shotLocation[3];
    s.shotLocation[2] = stats->shotLocation[6];
    s.shotLocation[3] = stats->shotLocation[4];
    s.shotLocation[4] = stats->shotLocation[1];
    s.shotLocation[5] = stats->shotLocation[5];
    s.shotLocation[6] = stats->shotLocation[2];
    return s;
}
void CGameSettings::CalculateCumulativeStats() {
    int mission = profile->saveData.mission;
    int index = profile->saveData.level - 1;
    if ((profile->saveData.stats.dirty && index != 15 && mission == 1) || mission == 5) {
        profile->saveData.stats.dirty = 0;
        SPlayerStats *total;
        if (mission == 5) total = &profile->profiles[profile->profileIndex[0]].coopLevelStats[index];
        else total = &profile->profiles[profile->profileIndex[0]].levelStats[index];
        total->shotsFired += profile->saveData.stats.shotsFired - profile->levelStats.shotsFired;
        total->hits += profile->saveData.stats.hits - profile->levelStats.hits;
        total->enemiesKilled += profile->saveData.stats.enemiesKilled - profile->levelStats.enemiesKilled;
        total->hitsTaken += profile->saveData.stats.hitsTaken - profile->levelStats.hitsTaken;
        if (g_Objectives.GetNumCompletedObjectives() > total->objectives) total->objectives = g_Objectives.GetNumCompletedObjectives();
        if (g_Objectives.GetNumCompletedBonusObjectives() > total->bonusObjectives) total->bonusObjectives = g_Objectives.GetNumCompletedBonusObjectives();
        total->shotLocation[0] += profile->saveData.stats.shotLocation[0] - profile->levelStats.shotLocation[0];
        total->shotLocation[3] += profile->saveData.stats.shotLocation[3] - profile->levelStats.shotLocation[3];
        total->shotLocation[6] += profile->saveData.stats.shotLocation[6] - profile->levelStats.shotLocation[6];
        total->shotLocation[4] += profile->saveData.stats.shotLocation[4] - profile->levelStats.shotLocation[4];
        total->shotLocation[1] += profile->saveData.stats.shotLocation[1] - profile->levelStats.shotLocation[1];
        total->shotLocation[5] += profile->saveData.stats.shotLocation[5] - profile->levelStats.shotLocation[5];
        total->shotLocation[2] += profile->saveData.stats.shotLocation[2] - profile->levelStats.shotLocation[2];
        if (mission == 5) {
            profile->profiles[profile->profileIndex[1]].coopLevelStats[index] = profile->profiles[profile->profileIndex[0]].coopLevelStats[index];
        }
        profile->levelStats = profile->saveData.stats;
    }
}
int CGameSettings::CalculatePerformanceRating(PerformanceStars &accuracy, PerformanceStars &damage, PerformanceStars &bonus) {
    LevelFileContentsStruct_ *tuning = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    {
        int one = 25, two = 35, three = 45;
        if (tuning) {
            if (tuning->data[71]->value) one = tuning->data[71]->value;
            if (tuning->data[72]->value) two = tuning->data[72]->value;
            if (tuning->data[73]->value) three = tuning->data[73]->value;
            if (one < 0) one = 0;
            if (two < 0) two = 0;
            if (three < 0) three = 0;
        }
        int percent;
        if (profile->saveData.stats.shotsFired) percent = profile->saveData.stats.hits * 100 / profile->saveData.stats.shotsFired;
        else percent = 0;
        if (percent >= three) accuracy = ThreeStars;
        else if (percent >= two) accuracy = TwoStars;
        else if (percent >= one) accuracy = OneStar;
        else accuracy = NoStars;
    }
    {
        int completed = g_Objectives.GetNumCompletedBonusObjectives();
        int three = g_Objectives.GetNumBonusObjectives();
        int one = 1, two = 2;
        if (tuning) {
            if (tuning->data[74]->value) one = tuning->data[74]->value;
            if (tuning->data[75]->value) two = tuning->data[75]->value;
            if (tuning->data[76]->value) three = tuning->data[76]->value;
            if (one < 0) one = 0;
            if (two < 0) two = 0;
            if (three < 0) three = 0;
        }
        if (completed >= three) bonus = ThreeStars;
        else if (completed >= two) bonus = TwoStars;
        else if (completed >= one) bonus = OneStar;
        else bonus = NoStars;
    }
    {
        int one = 200, two = 150, three = 100;
        if (tuning) {
            if (tuning->data[77]->value) one = tuning->data[77]->value;
            if (tuning->data[78]->value) two = tuning->data[78]->value;
            if (tuning->data[79]->value) three = tuning->data[79]->value;
            if (one < 0) one = 0;
            if (two < 0) two = 0;
            if (three < 0) three = 0;
        }
        int taken = profile->saveData.stats.hitsTaken;
        if (taken < three) damage = ThreeStars;
        else if (taken < two) damage = TwoStars;
        else if (taken < one) damage = OneStar;
        else damage = NoStars;
    }
    return damage == ThreeStars && bonus == ThreeStars && accuracy == ThreeStars;
}

void CGameSettings::SaveData() { MohLoader::Instance()->ValidateGameData(); }

void CGameSettings::LoadData() {
    loadedData = MohLoader::Instance()->gameDataValid;
}

void CGameSettings::SetControllerButtons(int index, int set, short *buttons, int count) {
    if (set > 1) return;
    if (index > 3) return;
    if (count <= 13) return;
    for (int i = 0; i < 14; i++) profile->profiles[index].buttons[set][i] = buttons[i];
}
void CGameSettings::GetControllerButtons(int index, int set, short *buttons, int count) {
    if (set > 1) return;
    if (index > 3) return;
    if (count <= 13) return;
    for (int i = 0; i < 14; i++) buttons[i] = profile->profiles[index].buttons[set][i];
}
void CGameSettings::CopyNameIntoSettings(const char *name, int player) {
    strncpy(profile->profiles[profile->profileIndex[player]].name, name, 8);
}
char *CGameSettings::GetNameFromSettings(int player) { return profile->profiles[profile->profileIndex[player]].name; }
int CGameSettings::Get_PlayerControllerSetting(int player) {
    int index = GetProfileIndexFromPlayerID(player);
    return profile->profiles[index].controllerSetting;
}

void CGameSettings::InitControllerFromOptions(int player) {
    int index = GetProfileIndexFromPlayerID(player);
    int padOption = profile->profiles[index].unknown_28 != 0;
    g_inputMgr.padOption = padOption;
    if (profile->profiles[index].controllerSetting <= 2) {
        short buttons[14];
        SetUpButtonConfig(profile->profiles[index].controllerSetting, buttons);
        ButtonArrayToKeymap(buttons, g_keymap);
        ButtonArrayToKeymap(buttons, g_config_keymap[player]);
    } else {
        ButtonArrayToKeymap(profile->profiles[index].buttons[profile->profiles[index].controllerSetting - 3], g_keymap);
        ButtonArrayToKeymap(profile->profiles[index].buttons[profile->profiles[index].controllerSetting - 3], g_config_keymap[player]);
    }
    g_inputMgr.SetMasterBlockVibrations(!profile->profiles[index].noVibration, player);
}

void CGameSettings::InitHUDFromOptions(int player) {
    CPlayerHudView *view = (CPlayerHudView *)g_scene.GetPlayer(player);
    view->hudOption = g_GameSettings.profile->profiles[player].hudOption;
}
void CGameSettings::InitAudioFromOptions(int player, bool) {
    SoundSetVolumes(g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].volumeA,
                    g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].volumeB);
}

void CGameSettings::InitCheatsFromOptions() {
    if (g_GameSettings.HasCheat(0)) {
        if (g_GameSettings.IsCheatActive(0)) g_cheats.allReplayItems = 1;
        else g_cheats.allReplayItems = 0;
    }
    if (g_GameSettings.HasCheat(1)) {
        if (g_GameSettings.IsCheatActive(1)) g_cheats.infiniteAmmo = 1;
        else g_cheats.infiniteAmmo = 0;
    }
    if (g_GameSettings.HasCheat(2)) {
        if (g_GameSettings.IsCheatActive(2)) g_cheats.oneShotKillsEnemies = 1;
        else g_cheats.oneShotKillsEnemies = 0;
    }
    if (g_GameSettings.HasCheat(3)) {
        if (g_GameSettings.IsCheatActive(3)) g_cheats.unknown_14 = 1;
        else g_cheats.unknown_14 = 0;
    }
    if (g_GameSettings.HasCheat(4)) {
        if (g_GameSettings.IsCheatActive(4)) g_cheats.keepGrenadeSpeed = 1;
        else g_cheats.keepGrenadeSpeed = 0;
    }
    if (g_GameSettings.HasCheat(5)) {
        if (g_GameSettings.IsCheatActive(5)) g_cheats.unknown_18 = 1;
        else g_cheats.unknown_18 = 0;
    }
    if (g_GameSettings.HasCheat(6)) {
        if (g_GameSettings.IsCheatActive(6)) g_cheats.unknown_8 = 1;
        else g_cheats.unknown_8 = 0;
    }
    if (g_GameSettings.HasCheat(7)) {
        if (g_GameSettings.IsCheatActive(7)) g_cheats.headShotsOnly = 1;
        else g_cheats.headShotsOnly = 0;
    }
    if (g_GameSettings.HasCheat(8)) {
        if (g_GameSettings.IsCheatActive(8)) g_cheats.unknown_2c = 1;
        else g_cheats.unknown_2c = 0;
    }
    if (g_GameSettings.HasCheat(9)) {
        if (g_GameSettings.IsCheatActive(9)) g_cheats.oneHitKills = 1;
        else g_cheats.oneHitKills = 0;
    }
    if (g_GameSettings.HasCheat(10)) {
        if (g_GameSettings.IsCheatActive(10)) g_cheats.invincible = 1;
        else g_cheats.invincible = 0;
    }
    if (g_GameSettings.HasCheat(11)) {
        if (g_GameSettings.IsCheatActive(11)) g_cheats.unknown_c = 1;
        else g_cheats.unknown_c = 0;
    }
}

int CGameSettings::GetSoundModeValue(int player) {
    if (OSGetSoundMode() == 0) return 0;
    int mode = profile->profiles[profile->profileIndex[player]].soundMode;
    switch (mode) {
    case 0: mode = 1; break;
    case 1: return 2;
    case 2: mode = 1; break;
    default: mode = 1; break;
    }
    return mode;
}
void CGameSettings::SetSoundModeValue(int player, ESoundMode mode) {
    switch (mode) {
    case 1: profile->profiles[profile->profileIndex[player]].soundMode = 0; break;
    case 2: profile->profiles[profile->profileIndex[player]].soundMode = 1; break;
    case 0: profile->profiles[profile->profileIndex[player]].soundMode = 2; break;
    default: profile->profiles[profile->profileIndex[player]].soundMode = 0; break;
    }
    if (mode == 0) OSSetSoundMode(0);
    else OSSetSoundMode(1);
}
bool CGameSettings::CurrentLevelIsShell() const {
    int mission = profile->saveData.mission;
    int level = profile->saveData.level;
    return mission == 1 && level == 16;
}
void CGameSettings::BindKeyToEvent(KEYMAP *map, unsigned short key, unsigned short event) {
    for (int i = 0; map[i].key != 0xffff; i++) {
        if (map[i].key == key) {
            map[i].event = event;
            return;
        }
    }
}

void CGameSettings::ButtonArrayToKeymap(short *buttons, KEYMAP *keymap) {
    BindKeyToEvent(keymap, 6, buttons[0]);
    BindKeyToEvent(keymap, 7, buttons[3]);
    BindKeyToEvent(keymap, 8, buttons[2]);
    BindKeyToEvent(keymap, 9, buttons[1]);
    BindKeyToEvent(keymap, 10, buttons[4]);
    BindKeyToEvent(keymap, 11, buttons[5]);
    BindKeyToEvent(keymap, 12, buttons[11]);
    BindKeyToEvent(keymap, 13, buttons[7]);
    BindKeyToEvent(keymap, 14, buttons[8]);
    BindKeyToEvent(keymap, 15, buttons[6]);
    BindKeyToEvent(keymap, 18, buttons[9]);
    BindKeyToEvent(keymap, 22, buttons[13]);
    BindKeyToEvent(keymap, 20, buttons[12]);
    BindKeyToEvent(keymap, 19, buttons[10]);
}

void CGameSettings::SetUpButtonConfig(int setting, short *buttons) {
    switch (setting) {
    case 0:
    default:
        buttons[0] = 0x12;
        buttons[1] = 0x10;
        buttons[2] = 0xf;
        buttons[3] = 0x11;
        buttons[4] = 0x800;
        buttons[5] = 0x200;
        buttons[6] = 0;
        buttons[7] = 1;
        buttons[8] = 0x100;
        buttons[9] = 0x400;
        buttons[10] = 1;
        buttons[11] = 0x100;
        buttons[12] = -1;
        buttons[13] = 0x10;
        break;
    case 1:
        buttons[0] = 0x12;
        buttons[1] = 0x10;
        buttons[2] = 0x11;
        buttons[3] = 0x15;
        buttons[4] = 0x800;
        buttons[5] = 4;
        buttons[6] = 6;
        buttons[7] = 7;
        buttons[8] = 2;
        buttons[9] = 0x400;
        buttons[10] = 1;
        buttons[11] = 2;
        buttons[12] = -1;
        buttons[13] = 0x200;
        break;
    case 2:
        buttons[0] = 0x12;
        buttons[1] = 0x10;
        buttons[2] = 0xf;
        buttons[3] = 0x11;
        buttons[4] = 0x800;
        buttons[5] = 0x400;
        buttons[6] = 0;
        buttons[7] = 1;
        buttons[8] = 1;
        buttons[9] = 0x100;
        buttons[10] = 0x200;
        buttons[11] = 1;
        buttons[12] = -1;
        buttons[13] = 0x10;
        break;
    case 3:
        buttons[0] = 0x12;
        buttons[1] = 0x10;
        buttons[2] = 0xf;
        buttons[3] = 0x11;
        buttons[4] = 0x800;
        buttons[5] = 0x400;
        buttons[6] = 0;
        buttons[7] = 1;
        buttons[8] = 1;
        buttons[9] = 0x100;
        buttons[10] = 0x200;
        buttons[11] = 1;
        buttons[12] = -1;
        buttons[13] = 0x10;
        break;
    }
}

int CGameSettings::PlayerLevelDataIndex(int mission, int level) {
    SPlayerLevelData *data = profile->profiles[profile->profileIndex[0]].levelData;
    for (int i = 0; i < 22; i++, data++) {
        if (data->mission == mission && data->level == level) return i;
    }
    return -1;
}

void CGameSettings::RestoreSaveData(unsigned int slot, unsigned int player) {
    slotBackupSlot = slot;
    slotBackupPlayer = player;
    profile->saveData = levelStartData = GetProfile(player)->saves[slot];
    profile->levelStats = profile->saveData.stats;
    GetProfile(player)->currentSaveSlot = slot;
}

void CGameSettings::RestoreSaveData() { profile->saveData = levelStartData; }

void CGameSettings::RestoreLevelStartData() {
    unsigned int i;
    profile->saveData.savePointID = 0;
    profile->saveData.stats.Reset();
    profile->levelStats.Reset();
    for (i = 0; i <= 3; i++) SetCurrentCompartmentID(i, i);
    LevelFileContentsStruct_ *tuning = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    unsigned int count = ((CompartmentListEntry *)tuning->data[101])->count;
    if (count > 1) {
        for (i = 0; i <= 3; i++) SetCurrentCompartmentID(i, 0);
        for (i = 0; i < count; i++) SetCurrentCompartmentID(i, ((CompartmentListEntry *)tuning->data[101])->ids[i]);
    }
    levelStartData = profile->saveData;
}

void CGameSettings::RestoreSlotBackup() {
    if (slotBackupValid) profile->profiles[profile->profileIndex[slotBackupPlayer]].saves[slotBackupSlot] = slotBackup;
}
void CGameSettings::RememberProfileDevices() {
    for (int i = 0; i < 4; i++) profileDevice[i] = profile->profiles[i].device;
}
void CGameSettings::RestoreProfileDevices() {
    for (int i = 0; i < 4; i++) profile->profiles[i].device = profileDevice[i];
}

int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);

static inline void RestoreFogStart(float start) {
    g_fog.start = start;
    g_fog.SetW();
    ContextExtension(EAGL::Device::Get()->GetCurrentRenderContext())->SetFogStart(start);
}

static inline void RestoreFogEnd(float end) {
    g_fog.end = end;
    g_fog.SetW();
    ContextExtension(EAGL::Device::Get()->GetCurrentRenderContext())->SetFogEnd(end);
}

static inline void RestoreFogColour(CColor c) {
    g_fog.colour = c;
    EAGL::Colour colour;
    unsigned int a = (c.a >> 1);
    unsigned int b = (c.b >> 1);
    unsigned int g = (c.g >> 1);
    unsigned int r = (c.r >> 1);
    colour.packed = (r << 24) | (g << 16) | (b << 8) | a;
    ContextExtension(EAGL::Device::Get()->GetCurrentRenderContext())->SetFogColour(colour);
}

void CGameSettings::RestoreSerializedData() {
    if (profile->saveData.savePointID) {
        serializeMode = 2;
        profile->saveData.buffer.LoadBegin();
        g_Objectives.Serialize();
        int players;
        SerializeValue(players, 4);
        for (int i = 0; i < g_NumPlayers; ++i) g_scene.GetPlayer(i)->RestoreSaveData();
        CColor colour;
        float start, end;
        SerializeValue(start);
        SerializeValue(end);
        SerializeValue(colour.r);
        SerializeValue(colour.g);
        SerializeValue(colour.b);
        SerializeValue(colour.a);
        RestoreFogStart(start);
        RestoreFogEnd(end);
        RestoreFogColour(colour);
        TriggerObject::Load();
        profile->saveData.buffer.LoadEnd();
        serializeMode = 0;
        BSSendMessage(393, 0, 0, 0, (void *)g_GameSettings.GetCurrentSavePointID());
    }
}

void CGameSettings::RestoreLevelAudio() {
    AmbientTrack_Select(profile->saveData.ambientTrack);
    MUSIC_SendEvent(profile->saveData.musicEvent);
}
void CGameSettings::RestoreCoreLevelStats() {
    SPlayerProfile *p = &profile->profiles[profile->profileIndex[0]];
    profile->saveData.stats = p->saves[p->currentSaveSlot].stats;
    profile->levelStats = profile->saveData.stats;
}
