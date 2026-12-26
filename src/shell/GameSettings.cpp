// GameSettings.cpp: CGameSettings, the settings singleton: the names of the language directories, the movie settings of
// game.cfg, statistics, levels, weapons carried between levels, cheats, medals, controller and sound options, saves and
// save points, and the profiles.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md, docs/research/frontend-popup-list.md and
// docs/research/frontend-profile-reset.md.
#include "profile.h"
#include "DwiContainers.h"
#include <map>
#include "Sphere.h"
#include "GameObjects.h"
#include "CRC.h"
#include "FEString.h"
#include "FESimpleImage.h"
#include "FEImage.h"
#include "ConfigFile.h"
#include "GameSettings.h"
#include "MohLoader.h"
#include "ShellManager.h"
#include <stdio.h>
#include <string.h>
#include "SoundControls.h"
#include "PauseMenu.h"
#include "Shell.h"
#include "PlayerObject.h"
#include "SceneNode.h"
#include "Objectives.h"
#include "ScriptFog.h"
#include "TriggerObject.h"
#include "Fog.h"
#include "CVector3.h"
#include "CQuaternion.h"
#include "CMatrix.h"
#include "SaveGameKeyboardPopup.h"
#include "ScriptSystem.h"

// Like DebugMsg, this discards its arguments.
inline void iDebugMsg(const char *, ...) {}
extern int g_bMPEndLevel;
extern "C" unsigned int OSGetSoundMode(void);
extern "C" void OSSetSoundMode(unsigned int);
extern "C" unsigned char OSGetLanguage(void);
// Absolute linker symbol: the loader's reservation for SCoreGameSettings.
extern char GameSettingReserve[];
#define IsCoop() (g_Shell.inCoop || g_bCoopMultiplayer)
extern KEYMAP g_keymap[64];
extern KEYMAP g_config_keymap[4][64];
// A resource record holding a counted list of compartment IDs.
struct CompartmentListEntry { int unknown_0; unsigned int count; int ids[1]; };
extern "C" int atoi(const char *);

// Nothing left in the game uses this. It is a public constant because the startup function has its name.
extern const char emptyString[] = " ";

char *g_LanguageDir[] = {
    "ENGLISH", "ENGLISH", "SPANISH", "ITALIAN", "GERMAN", "FRENCH", "DUTCH", "SWEDISH", "DANISH", "KOREAN", "TCHINESE", "SCHINESE",
    "JAPANESE",
};
unsigned int SPlayerProfile::VERSION = atoi("411");

void SPlayerStats::Reset() {
    dirty = 0;
    enemiesKilled = 0;
    hits = 0;
    hitsTaken = 0;
    unknown_a = 0;
    objectives = 0;
    bonusObjectives = 0;
    shotLocation[0] = 0;
    shotLocation[3] = 0;
    shotLocation[6] = 0;
    shotLocation[4] = 0;
    shotLocation[1] = 0;
    shotLocation[5] = 0;
    shotLocation[2] = 0;
    for (int i = 0; i < 8; i++) {
        entries[i].value = 0;
        entries[i].count = 0;
    }
    shotsFired = 0;
    levelTimer = 0;
}
SSaveData::SSaveData()
    : level(0), mission(0), ambientTrack(-12), savePointID(0), levelWon(0), unknownBits(0), musicEvent(-1), oneShotBank(-1), unknown_144(0) {
    for (unsigned int i = 0; i < 4; i++) compartmentID[i] = i;
    TotalReset();
}
void SSaveData::TotalReset() {
    mission = 0;
    level = 0;
    LevelReset();
}
void SSaveData::LevelReset() {
    savePointID = 0;
    levelWon = 0;
    unknownBits = 0;
    ambientTrack = -12;
    oneShotBank = -1;
    musicEvent = -1;
    for (unsigned int player = 0; player < 2; player++) {
        currentWeapon[player] = 0;
        health[player] = 0.0f;
        for (int i = 0; i < 8; i++) ammo[player][i].Reset();
    }
    stats.Reset();
}

void SCoreGameSettings::TotalReset() {
    int one = 1;
    wasLastGameSinglePlayer = one;
    mpSetup.flags &= ~0x40000000;
    mpSetup.playerCount = one;
    mpSetup.weaponSet = one;
    for (int i = 0; i < 4; ++i)
        profileIndex[i] = i;
    teamScore[0] = teamScore[1] = 0;

    for (int i = 0; i < 4; ++i) {
        mpSetup.players[i].restartIndex = 0;
        mpSetup.players[i].bodyIndex = 0;
        mpSetup.players[i].maxHealth = 100;
        mpSetup.players[i].unknown_e = 0;
        mpSetup.players[i].controllerPort = i;
        mpSetup.players[i].bit8 = 0;
        mpSetup.players[i].bit9 = 1;
        mpSetup.players[i].bit10 = 0;
        mpSetup.players[i].bit11 = 1;
        mpSetup.players[i].bit12 = 1;
        mpSetup.players[i].view = i;
        sprintf(mpSetup.players[i].name, "Player %d", i + 1);
    }
    for (int i = 7; i >= 0; --i)
        (botSlots + i)->unknown_1 = 0;
    for (unsigned int i = 0; i < 4; ++i)
        profiles[i].TotalReset();

    saveData.TotalReset();
    saveData.mission = 1;
    saveData.level = 16;
    unknown_321e4 = -1;
    unknown_321e6 = 0;
}

static inline void ResetStats(SDMStats *stats) {
    stats->unknown_0 = 0;
    stats->kills = 0;
    stats->deaths = 0;
    stats->score = 0;
    stats->teamKills = 0;
    stats->unknown_14 = 0;
}

void SCoreGameSettings::ResetDMStats() {
    for (int i = 0; i < 8; ++i)
        ResetStats(&dmStats[i]);
    teamScore[0] = teamScore[1] = 0;
}

CMovieSettings::CMovieSettings() {}
void CMovieSettings::Reset() {
    movieLoad = 0;
    movieMemory = 0;
    introMovie[0] = 0;
    introText[0] = 0;
    introTime[0] = 0;
    outroMovie[0] = 0;
    outroText[0] = 0;
    outroTime[0] = 0;
    creditsMovie[0] = 0;
    creditsText[0] = 0;
    creditsTime[0] = 0;
    movieFont[0] = 0;
    movieBack[0] = 0;
}
void CMovieSettings::Load(CConfigFile &config, int mission, int level) {
    char name[64];
    sprintf(name, "%s", "game");
    LoadSection(config, name);
    sprintf(name, "%d", mission);
    LoadSection(config, name);
    sprintf(name, "%d_%d", mission, level);
    LoadSection(config, name);
}
void CMovieSettings::LoadSection(CConfigFile &config, const char *section) {
    if (config.SetSection(section)) {
        config.AsBool("movie_load", movieLoad);
        config.AsInt("movie_memory", movieMemory);
        config.AsString("intro_movie", introMovie, 64);
        config.AsString("intro_text", introText, 64);
        config.AsString("intro_time", introTime, 64);
        config.AsString("outro_movie", outroMovie, 64);
        config.AsString("outro_text", outroText, 64);
        config.AsString("outro_time", outroTime, 64);
        config.AsString("credits_movie", creditsMovie, 64);
        config.AsString("credits_text", creditsText, 64);
        config.AsString("credits_time", creditsTime, 64);
        config.AsString("historical_movie", historicalMovie, 64);
        config.AsString("historical_text", historicalText, 64);
        config.AsString("historical_time", historicalTime, 64);
        config.AsString("letter_movie", letterMovie, 64);
        config.AsString("letter_text", letterText, 64);
        config.AsString("letter_time", letterTime, 64);
        config.AsString("movie_font", movieFont, 64);
        config.AsString("movie_back", movieBack, 64);
        int mission, level;
        config.AsInt("next_mission", mission);
        config.AsInt("next_level", level);
        g_GameSettings.SetNextMissionAndLevel(mission, level, g_GameSettings.GetCurrentSavePointID());
    }
}
CGameSettings::CGameSettings() : profile((SCoreGameSettings *)MohLoader::GameData()), unknown_a8(1) {
    if ((unsigned int)GameSettingReserve < sizeof(SCoreGameSettings)) {
        char message[512];
        sprintf(message, "\n\nERROR!\n\nThere is not enough memory reserved\nin the loader for a copy of\nSCoreGameSettings.  Please fix.\n\nsizeof( settings reserve  ) = %6d.\nsizeof( SCoreGameSettings ) = %6d.\n", GameSettingReserve, sizeof(SCoreGameSettings));
    }
    serializeMode = 0;
    savePointPending = 0;
    savePointSoft = 0;
}
void CGameSettings::PerformTotalReset(const char *name) {
    PerformTotalReset();
    CopyNameIntoSettings(name, 0);
}
void CGameSettings::PerformTotalReset() {
    profile->TotalReset();
    for (unsigned int i = 0; i <= 3; i++) {
        SetUpButtonConfig(0, profile->profiles[i].buttons[0]);
        SetUpButtonConfig(0, profile->profiles[i].buttons[1]);
    }
    loadedData = 0;
    unknown_a8 = 1;
    unknown_ac = 0;
    nextMission = 1;
    nextLevel = 16;
    CopyNameIntoSettings("DEFAULT", 0);
    for (int p = 0; p <= 3; p++) InitializeFinishedLevelData(p);
    UnlockLevel(1, false);
    UnlockLevel(1, true);
}

void CGameSettings::Init() {
    if (MohLoader::Instance()->gameDataValid != 1) {
        g_GameSettings.profile->language = -1;
        g_GameSettings.PerformTotalReset();
    }
    printf("(FYI) sizeof( SCoreGameSettings ) = %d bytes.  Reserved = %d bytes\n", sizeof(SCoreGameSettings), GameSettingReserve);
    printf("(FYI) sizeof( SPlayerProfile    ) = %d bytes.\n", sizeof(SPlayerProfile));
    LoadData();
    g_GameFlow.levelIsShell = CurrentLevelIsShell();
    {
        CConfigFile config("data\\game.cfg");
        movies.Load(config, g_GameSettings.profile->saveData.mission, g_GameSettings.profile->saveData.level);
        SetSkuType(config);
    }
    if (profile->language == -1) {
        switch (skuType) {
        case 0: Set_Language((ELanguages)0); break;
        case 2: Set_Language((ELanguages)5); break;
        case 3: Set_Language((ELanguages)4); break;
        case 7: Set_Language((ELanguages)12); break;
        case 6: Set_Language((ELanguages)10); break;
        case 5: Set_Language((ELanguages)9); break;
        case 4: Set_Language((ELanguages)2); break;
        case 1:
            profile->profiles[profile->profileIndex[0]].languageSelected = skuType;
            switch (OSGetLanguage()) {
            case 3: Set_Language((ELanguages)2); break;
            case 4: Set_Language((ELanguages)3); break;
            case 5: Set_Language((ELanguages)6); break;
            case 2:
            default:
                Set_Language((ELanguages)1);
                profile->profiles[profile->profileIndex[0]].languageSelected = 0;
                break;
            }
            break;
        default: Set_Language((ELanguages)0); break;
        }
    }
    g_Shell.InitMovies();
    if (loadedData && profile->saveData.levelWon) {
        SCoreGameSettings *core = profile;
        int shell = 0;
        if (core->saveData.mission == 1) shell = core->saveData.level == 16;
        if (!shell) {
            unsigned int bits = core->mpSetup.flags;
            int multiplayer = (bits >> 30) & 1;
            int coop = (bits >> 27) & 1;
            int teamDM = (bits >> 24) & 1;
            g_bInMultiplayerMode = multiplayer;
            g_bCoopMultiplayer = coop;
            g_bTeamDM = teamDM;
            if (multiplayer) {
                core->wasLastGameSinglePlayer = shell;
                g_NumPlayers = profile->mpSetup.playerCount;
            } else if (coop) {
                core->wasLastGameSinglePlayer = multiplayer;
                g_NumPlayers = 2;
            } else g_NumPlayers = 1;
        }
        printf("Beat level %d\n", profile->profiles[profile->profileIndex[0]].prevLevel);
    }
    ResetCurrentLevelStats();
    ResetLevelTimer();
    profile->saveData.levelWon = 0;
    InitControllerFromOptions(0);
    InvalidateSlotBackup();
}
void CGameSettings::InvalidateSlotBackup() { slotBackupValid = 0; }
void CGameSettings::PerformLevelReset() {
    movies.Reset();
    {
        CConfigFile config("data\\game.cfg");
        movies.Load(config, g_GameSettings.profile->saveData.mission, g_GameSettings.profile->saveData.level);
    }
    if (profile->saveData.savePointID == 0) {
        ResetCurrentLevelStats();
        profile->saveData.levelWon = 0;
        profile->saveData.LevelReset();
        g_GameSettings.SetNextMissionAndLevel(1, 16, 0);
    }
}
void CGameSettings::SetPrevMissionAndLevel(unsigned int mission, unsigned int level) {
    profile->profiles[profile->profileIndex[0]].prevMission = mission;
    if (IsCoop()) {
        profile->profiles[profile->profileIndex[0]].coopPrevLevel = level;
        profile->profiles[profile->profileIndex[1]].coopPrevLevel = level;
    } else profile->profiles[profile->profileIndex[0]].prevLevel = level;
}
void CGameSettings::SetNextMissionAndLevel(unsigned int mission, unsigned int level, int savePoint) {
    nextMission = mission;
    nextLevel = level;
    profile->saveData.savePointID = savePoint;
}
void CGameSettings::SetCurrentMissionAndLevel(unsigned int mission, unsigned int level) {
    profile->saveData.mission = mission;
    profile->saveData.level = level;
}
void CGameSettings::Set_Language(ELanguages language) {
    profile->language = language;
    switch (language) {
    case 0: languageIndex = 0; languageCode = ""; break;
    case 2: languageIndex = 1; languageCode = "s"; break;
    case 3: languageIndex = 2; languageCode = "i"; break;
    case 4: languageIndex = 0; languageCode = ""; break;
    case 5: languageIndex = 3; languageCode = ""; break;
    default: languageIndex = 0; languageCode = ""; break;
    }
    languageCode = "";
}
void CGameSettings::ResetCurrentLevelStats() {
    profile->saveData.stats.Reset();
    profile->levelStats.Reset();
}
void CGameSettings::Set_shotsFired(unsigned int count, bool) {
    profile->saveData.stats.dirty = 1;
    profile->saveData.stats.shotsFired += count;
}
void CGameSettings::Set_hits(unsigned int count, bool) {
    profile->saveData.stats.dirty = 1;
    profile->saveData.stats.hits += count;
}
void CGameSettings::Set_hitsTaken(unsigned int count, bool) {
    profile->saveData.stats.dirty = 1;
    profile->saveData.stats.hitsTaken += count;
}
void CGameSettings::Set_enemiesKilled(unsigned int count, bool) {
    profile->saveData.stats.dirty = 1;
    profile->saveData.stats.enemiesKilled += count;
}
void CGameSettings::Set_shotLocation(unsigned int count, EShotLocations location, bool) {
    profile->saveData.stats.dirty = 1;
    profile->saveData.stats.shotLocation[location] += count;
}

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
    int limit = profile->mpSetup.scoreLimit;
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
    if (player->flags.hideWeapon) return;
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
    CPlayerObject *view = g_scene.GetPlayer(player);
    view->hud.hudOption = g_GameSettings.profile->profiles[player].hudOption;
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

// Stand-in for a function the original linker dropped: the pool holds this name and a 0.0 between the strings of
// CalculateCumulativeStats and StoreSaveData. The typewriter is a shell sound; what the function did with it is unknown.
float RemovedFunction(const char **name) {
    *name = "Typewriter";
    return 0.0f;
}

void CGameSettings::StoreSaveData(unsigned int slot, unsigned int player) {
    slotBackupSlot = slot;
    slotBackupPlayer = player;
    profile->profiles[profile->profileIndex[player]].currentSaveSlot = slot;
    StoreSaveData(true);
    profile->saveData.saveTime = Timestamp::Now();
    slotBackup = profile->profiles[profile->profileIndex[player]].saves[slot];
    slotBackupValid = 1;
    profile->profiles[profile->profileIndex[player]].saves[slot] = profile->saveData;
}
void CGameSettings::StoreSaveData(bool serialize) {
    SoundGetOneShotBankID(profile->saveData.oneShotBank);
    SoundGetAmbientTrackEvent(profile->saveData.ambientTrack);
    SoundGetMusicEventID(profile->saveData.musicEvent);
    if (serialize && profile->saveData.savePointID) {
        serializeMode = 1;
        profile->saveData.buffer.SaveBegin();
        g_Objectives.Serialize();
        SerializeValue(g_NumPlayers, 4);
        for (int i = 0; i < g_NumPlayers; i++) g_scene.GetPlayer(i)->StoreSaveData();
        float start = g_fog.start;
        float end = g_fog.end;
        CColor colour = g_fog.colour;
        SerializeValue(start);
        SerializeValue(end);
        SerializeValue(((unsigned char *)&colour)[0]);
        SerializeValue(((unsigned char *)&colour)[1]);
        SerializeValue(((unsigned char *)&colour)[2]);
        SerializeValue(((unsigned char *)&colour)[3]);
        TriggerObject::Save();
        printf("<!!!> The bitstream required %d bytes.\n", profile->saveData.buffer.Used());
        profile->saveData.buffer.SaveEnd();
        serializeMode = 0;
    }
    levelStartData = profile->saveData;
}

void CGameSettings::Validate() {}
void CGameSettings::SerializeValue(unsigned int &value, unsigned int bits) {
    if (serializeMode == 1 || serializeMode == 3) profile->saveData.buffer.Save(value, bits);
    else if (serializeMode == 2) value = profile->saveData.buffer.Load(bits);
}
void CGameSettings::SerializeValue(int &value, unsigned int bits) { SerializeValue((unsigned int &)value, bits); }
void CGameSettings::SerializeValue(unsigned char &value) {
    unsigned int temp = value;
    unsigned int &ref = temp;
    SerializeValue(ref, 9);
    value = ref;
}
void CGameSettings::SerializeValue(bool &value) {
    if (serializeMode == 1 || serializeMode == 3) profile->saveData.buffer.Save(value, 1);
    else if (serializeMode == 2) value = profile->saveData.buffer.Load(1) != 0;
}
void CGameSettings::SerializeValue(float &value) { SerializeValue((unsigned int &)value, 32); }
void CGameSettings::SerializeValue(CVector3 &v) {
    SerializeValue(v.x);
    SerializeValue(v.y);
    SerializeValue(v.z);
}
void CGameSettings::SerializeValue(CQuaternion &q) {
    SerializeValue(q.x);
    SerializeValue(q.y);
    SerializeValue(q.z);
    SerializeValue(q.w);
}

// Inferred view of a matrix as its sixteen numbers.
struct MatrixValues { float value[16]; };

void CGameSettings::SerializeDelta(const CMatrix &base, CMatrix &value) {
    const MatrixValues &defaults = reinterpret_cast<const MatrixValues &>(base);
    MatrixValues &values = reinterpret_cast<MatrixValues &>(value);
    bool same = true;
    if (SerializingOut()) {
        for (unsigned int i = 0; i < 16; ++i) {
            if (defaults.value[i] != values.value[i]) { same = false; break; }
        }
    }
    SerializeValue(same);
    if (!same) {
        for (unsigned int i = 0; i < 16; ++i) {
            bool changed = false;
            if (SerializingOut() && defaults.value[i] != values.value[i]) changed = true;
            SerializeValue(changed);
            if (changed) SerializeValue(values.value[i]);
        }
    }
}

int CGameSettings::SerializingIn() const { return serializeMode == 2; }
int CGameSettings::SerializingOut() const { return serializeMode == 1; }
static int g_bSavePointSoft[32];
static int g_uSavePointID[32];
static int findSavePointSlot(int id) {
    int i;
    for (i = 0; i < 32; i++) if (g_uSavePointID[i] == id) return i;
    for (i = 0; i < 32; i++) if (g_uSavePointID[i] == 0) return i;
    return -1;
}
void CGameSettings::RegisterSavePoint(int id, bool soft) {
    int slot = findSavePointSlot(id);
    g_bSavePointSoft[slot] = soft;
    g_uSavePointID[slot] = id;
}
void CGameSettings::TriggerSavePointResponse(int id, bool soft) {
    if (APlayerStartExistsForSavePoint(id)) {
        savePointPending = 1;
        savePointSoft = soft;
        profile->saveData.savePointID = (unsigned char)id;
    }
}

void CGameSettings::PerformSavePointResponse() {
    if (savePointPending) {
        if (savePointSoft) {
            StoreSaveData(true);
        } else {
            if (g_PauseScreen.paused)
                return;
            int saved = g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].saveNamed;
            if (!saved)
                CSaveGameKeyboardPopup::Instance()->CreateName();
            if (g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].saveNamed)
                g_PauseScreen.PushSaveScreen();
        }
        savePointPending = 0;
        savePointSoft = 0;
    }
}

SSaveData *CGameSettings::GetSaveData(unsigned int slot, unsigned int player) const {
    return &profile->profiles[profile->profileIndex[player]].saves[slot];
}
void CGameSettings::SetCurrentCompartmentID(unsigned int player, int id) { profile->saveData.compartmentID[player] = id; }
int CGameSettings::GetCurrentCompartmentID(unsigned int player) const { return profile->saveData.compartmentID[player]; }
int CGameSettings::GetCurrentOneShotBankID() { return profile->saveData.oneShotBank; }
int CGameSettings::GetCurrentSavePointID() const { return profile->saveData.savePointID; }

void CGameSettings::SetSkuType(CConfigFile &config) {
    char sku[40];
    config.SetSection("game");
    config.AsString("sku", sku, sizeof(sku));
    if (!strcasecmp(sku, "us")) skuType = 0;
    else if (!strcasecmp(sku, "multi")) skuType = 1;
    else if (!strcasecmp(sku, "fre")) skuType = 2;
    else if (!strcasecmp(sku, "ger")) skuType = 3;
    else if (!strcasecmp(sku, "spa")) skuType = 4;
    else if (!strcasecmp(sku, "kr")) skuType = 5;
    else if (!strcasecmp(sku, "tw")) skuType = 6;
    else if (!strcasecmp(sku, "jp")) skuType = 7;
    else {
        skuType = 0;
        DebugMsg("Invalid SKU in game.cfg!\n");
    }
}

int CGameSettings::HasBeenUnlocked(int level) const {
    int mask = 1 << level;
    int unlocked;
    if (IsCoop()) unlocked = profile->profiles[profile->profileIndex[0]].coopUnlockedLevels;
    else unlocked = profile->profiles[profile->profileIndex[0]].unlockedLevels;
    if (unlocked & mask) return 1;
    return 0;
}
void CGameSettings::AddCheat(int cheat) {
    if (IsCoop()) {
        int mask = 1 << cheat;
        profile->profiles[profile->profileIndex[0]].coopCheats |= mask;
        profile->profiles[profile->profileIndex[1]].coopCheats |= mask;
    } else profile->profiles[profile->profileIndex[0]].cheats |= 1 << cheat;
}
void CGameSettings::UnlockLevel(int level, bool invert) {
    int coop = 0;
    if (IsCoop()) coop = 1;
    if (invert) coop ^= 1;
    if (coop) {
        profile->profiles[profile->profileIndex[0]].coopUnlockedLevels |= 1 << level;
        profile->profiles[profile->profileIndex[1]].coopUnlockedLevels |= profile->profiles[profile->profileIndex[0]].coopUnlockedLevels;
    } else profile->profiles[profile->profileIndex[0]].unlockedLevels |= 1 << level;
}

void CGameSettings::Set_currentDifficulty(unsigned char level) {
    if (IsCoop()) {
        profile->profiles[profile->profileIndex[0]].coopDifficulty =
            profile->profiles[profile->profileIndex[1]].coopDifficulty = level;
    } else {
        profile->profiles[profile->profileIndex[0]].difficulty = level;
    }
}

int CGameSettings::HasMedal(int medal) const {
    if (IsCoop()) return (profile->profiles[profile->profileIndex[0]].coopMedals >> medal) & 1;
    return (profile->profiles[profile->profileIndex[0]].medals >> medal) & 1;
}
int CGameSettings::HasCheat(int cheat) const {
    if (IsCoop()) return 0;
    return (profile->profiles[profile->profileIndex[0]].cheats >> cheat) & 1;
}
int CGameSettings::IsCheatActive(int cheat) const {
    if (IsCoop()) return 0;
    return (profile->profiles[profile->profileIndex[0]].activeCheats >> cheat) & 1;
}
void CGameSettings::ActivateCheat(int cheat, bool active) {
    if (IsCoop()) return;
    if (active) profile->profiles[profile->profileIndex[0]].activeCheats |= 1 << cheat;
    else profile->profiles[profile->profileIndex[0]].activeCheats &= ~(1 << cheat);
}
int CGameSettings::Get_currentDifficulty() const {
    if (IsCoop()) return profile->profiles[profile->profileIndex[0]].coopDifficulty;
    return profile->profiles[profile->profileIndex[0]].difficulty;
}

int CGameSettings::GetProfilesCRCValue() {
    CCRC *crc = CCRC::New32();
    crc->Add((unsigned char *)profile->profiles, 0x31660);
    unsigned int result = crc->GetValue();
    delete crc;
    return result;
}

int CGameSettings::GetProfileIndexFromPlayerID(int player) {
    if (g_bCoopMultiplayer || g_Shell.inCoop) return profile->profileIndex[player];
    if (g_bInMultiplayerMode || g_Shell.inMultiplayer) return profile->profileIndex[player];
    return 0;
}
int CGameSettings::GetPlayerIDFromProfileIndex(int index) {
    if (g_bCoopMultiplayer || g_Shell.inCoop || g_bInMultiplayerMode || g_Shell.inMultiplayer) {
        for (int i = 0; i < 4; i++) if (profile->profileIndex[i] == index) return i;
    }
    return 0;
}
int CGameSettings::WasLastGameSinglePlayer() { return profile->wasLastGameSinglePlayer; }
SPlayerProfile *CGameSettings::GetProfile(unsigned int player) { return &profile->profiles[profile->profileIndex[player]]; }

// Inferred inline helper.
static inline void ResetCheats(CShippingCheats &cheats) {
    cheats.invincible = false;
    cheats.unknown_10 = 0.0f;
    cheats.infiniteAmmo = false;
    cheats.unknown_8 = false;
    cheats.unknown_c = false;
    cheats.unknown_14 = false;
    cheats.unknown_18 = false;
    cheats.keepGrenadeSpeed = false;
    cheats.headShotsOnly = false;
    cheats.oneHitKills = false;
    cheats.oneShotKillsEnemies = false;
    cheats.unknown_2c = false;
    cheats.hugeArms = false;
    cheats.allReplayItems = false;
}
// Inferred inline helper.
static inline void ClearLevel(SPlayerLevelData &data, int initialLevel) {
    data.level = initialLevel;
    data.mission = 0;
    data.finished = 0;
    data.health = 0.0f;
}
void SPlayerProfile::TotalReset() {
    ResetCheats(g_cheats);

    device = 0xbad;
    volumeB = volumeA = 0.8f;
    if (OSGetSoundMode() == 0) soundMode = 2;
    else soundMode = 0;
    unknown_29 = 1;
    unknown_28 = 0;
    noVibration = 1;
    unknown_20 = 0.3f;
    unknown_24 = 0.5f;

    if (g_GameSettings.skuType == 1 && g_GameSettings.profile->language != 0)
        languageSelected = 1;
    else
        languageSelected = 0;
    prevMission = 1;
    unknown_66 = 0;
    currentSaveSlot = 0;
    prevLevel = 1;
    unknownBit1 = 0;
    unknownBit2 = 0;
    hudOption = 1;
    saveNamed = 0;
    unknownBit3 = 0;
    controllerSetting = 0;
    difficulty = 2;

    for (unsigned int i = 0; i < 20; ++i) saves[i].TotalReset();
    for (unsigned int i = 0; i < 11; ++i) {
        levelStats[i].Reset();
        coopLevelStats[i].Reset();
    }

    medals = 0;
    unlockedLevels = 0;
    coopPrevLevel = 1;
    unknown_c4e3a = 1;
    coopDifficulty = 2;
    filmCanisters[0] = 0;
    filmCanisters[1] = 0;
    unknown_c4e4 = 15;
    unknown_c4e3b = 1;
    replayItems = 0;
    unknown_c4e4a = 1;
    unknown_c4e4b = 0;
    cheats = 0;
    activeCheats = 0;
    unknown_bf65 = 0;
    coopMedals = 0;
    coopUnlockedLevels = 0;
    coopCheats = 0;
    unknown_c4e5 = 0;
    unknown_c4e6 = 20;
    unknown_c4e1 = 0;
    unknown_c4e2 = 15;

    for (int i = 0; i < 16; ++i) {
        for (int j = 16; j >= 0; --j) favorites[i][j] = 0;
    }
    strncpy(onlineName, "DEFAULT", 17);
    int initialLevel = 0;

    for (int i = 0; i < 22; ++i) ClearLevel(levelData[i], initialLevel);
}
