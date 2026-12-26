// AI-assisted scoped reconstruction from GR8E69; see docs/Script.md.
#ifndef GAME_GAME_SETTINGS_H
#define GAME_GAME_SETTINGS_H
#include "BitBuffer.h"

// How many people play and how. Defined in Moh3.cpp.
extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;
extern int g_bTeamDM;
extern int g_NumPlayers;

// Class and struct tags SPlayerStats, SSaveData, SCRC_Ammo, SPlayerProfile, SCoreGameSettings
// and CMovieSettings come from method symbols. Member names are descriptive unless a method
// symbol names them (shotsFired, hits, hitsTaken, enemiesKilled, shotLocation).
// Each struct holds the members that reconstructed code touches, at the observed offsets.

struct SCRC_Ammo {
    int weaponId;          // +0x0
    unsigned short ammoA;  // +0x4
    unsigned short ammoB;  // +0x6
    unsigned int selectable : 1; // +0x8, top bit
    SCRC_Ammo() { Reset(); }
    void Reset() {
        weaponId = 0;
        ammoB = ammoA = 0;
        selectable = 0;
    }
};

struct SPlayerStatsEntry {
    int value;           // +0
    unsigned short count; // +4
    SPlayerStatsEntry() : value(0), count(0) {}
};

struct SPlayerStats {
    unsigned short shotsFired;      // +0x00
    unsigned short hits;            // +0x02
    unsigned short objectives;      // +0x04; completed objectives, per CalculateCumulativeStats.
    unsigned short bonusObjectives; // +0x06; completed bonus objectives.
    unsigned short hitsTaken;       // +0x08
    unsigned short unknown_a;       // +0x0a
    unsigned short enemiesKilled;   // +0x0c
    unsigned short shotLocation[7]; // +0x0e; indexed by EShotLocations.
    int levelTimer;                 // +0x1c; UpdateLevelTimer adds to it.
    SPlayerStatsEntry entries[8];   // +0x20
    int dirty;                      // +0x60; set by every Set_ stat method.
    SPlayerStats() { Reset(); }
    void Reset();
};

// Class name and Now from symbols; ToString takes one. Member names follow the field widths and
// the order Now copies OSCalendarTime's members into them.
struct Timestamp {
    unsigned short year;     // +0x0
    unsigned int month : 4;  // +0x2
    unsigned int day : 6;
    unsigned int hour : 5;
    unsigned int minute : 6; // +0x4
    unsigned int second : 6;
    static Timestamp Now();
    Timestamp() { year = 0; month = 0; day = 0; hour = 0; minute = 0; second = 0; }
};

// The level state kept in the shared settings and in each profile's save slots.
struct SSaveData {
    unsigned char mission;           // +0x000
    unsigned char level;             // +0x001
    unsigned int savePointID : 6;    // Top six bits of the half word at +0x002.
    unsigned int levelWon : 1;       // Mask 0x200 of the word at +0x000.
    unsigned int unknownBits : 8;
    unsigned int quitFlag : 1;       // Low bit of the word at +0x000; set by CPauseMenu::QuitToShell.
    int ambientTrack;                // +0x004
    int oneShotBank;                 // +0x008
    int musicEvent;                  // +0x00c
    int currentWeapon[2];            // +0x010; indexed by player.
    SCRC_Ammo ammo[2][8];            // +0x018; indexed by player, then by slot.
    float health[2];                 // +0x0d8; indexed by player.
    SPlayerStats stats;              // +0x0e0
    int unknown_144;                 // +0x144
    unsigned char compartmentID[4];  // +0x148; indexed by player.
    BitBuffer buffer;                // +0x14c; holds the serialized scene.
    Timestamp saveTime;              // +0x94c
    SSaveData();
    void TotalReset();
    void LevelReset();
};

// One stored save profile; 0xc598 bytes. The bit masks use bit n for level n.
struct SPlayerLevelData {
    unsigned char mission;         // +0
    unsigned char level;           // +1
    unsigned int finished : 1;     // +2, top bit.
    float health;                  // +4
};

// The controller options screen's settings. The field names follow the buttons the handler ties them to.
struct SControllerPrefs {
    float analogSensitivity; // +0x0
    float turnSpeed;         // +0x4
    unsigned char invertY;   // +0x8
    unsigned char crosshairs; // +0x9
    unsigned char vibrate;   // +0xa
};
struct SPlayerProfile {
    char name[12];                   // +0x0000
    int device;                      // +0x000c; saved by RememberProfileDevices.
    unsigned char controllerSetting; // +0x0010
    unsigned char difficulty;        // +0x0011
    unsigned char unknown_12[2];
    float volumeA;                   // +0x0014; first SoundSetVolumes argument.
    float volumeB;                   // +0x0018; second SoundSetVolumes argument.
    unsigned char soundMode;         // +0x001c
    unsigned char unknown_1d[3];
    union {
        SControllerPrefs controllerPrefs; // +0x0020; copied whole by HandlerControllerOptions.
        struct {
            float unknown_20;                // +0x0020; set to 0.3 by TotalReset.
            float unknown_24;                // +0x0024; set to 0.5 by TotalReset.
            unsigned char unknown_28;        // +0x0028; copied to g_inputMgr as a flag by InitControllerFromOptions.
            unsigned char unknown_29;        // +0x0029
            unsigned char noVibration;       // +0x002a; SetMasterBlockVibrations gets its inverse.
            unsigned char unknown_2b;
        };
    };
    unsigned int languageSelected : 1; // +0x002c; the upper half of this word holds option bits.
    unsigned int unknownBit1 : 1;
    unsigned int unknownBit2 : 1;
    unsigned int unknownBit3 : 1;
    unsigned int hudOption : 1;      // InitHUDFromOptions copies it to the player.
    unsigned int saveNamed : 1;      // Tested before the save screen; the keyboard popup runs otherwise.
    unsigned int optionBits : 10;
    short buttons[2][14];            // +0x002e
    unsigned char unknown_66;        // +0x0066
    unsigned char prevMission;       // +0x0067
    unsigned char prevLevel;         // +0x0068
    unsigned char currentSaveSlot;   // +0x0069
    unsigned char unknown_6a[2];
    SSaveData saves[20];             // +0x006c
    SPlayerStats levelStats[11];     // +0xbafc; indexed by level - 1.
    int medals;                      // +0xbf48
    int unlockedLevels;              // +0xbf4c
    int filmCanisters[2];            // +0xbf50; indexed by canister type.
    int replayItems;                 // +0xbf58
    int cheats;                      // +0xbf5c
    int activeCheats;                // +0xbf60
    unsigned char coopDifficulty;    // +0xbf64
    unsigned char unknown_bf65;      // +0xbf65
    unsigned char coopPrevLevel;     // +0xbf66
    unsigned char unknown_bf67;
    SPlayerStats coopLevelStats[11]; // +0xbf68; indexed by level - 1.
    int coopMedals;                  // +0xc3b4
    int coopUnlockedLevels;          // +0xc3b8
    int coopCheats;                  // +0xc3bc
    union {
        char names[17][17]; // +0xc3c0, TotalReset writes "DEFAULT" to the first.
        struct {
            char onlineName[17];
            char favorites[16][17];
        };
    };
    unsigned char unknown_c4e1;      // +0xc4e1
    unsigned char unknown_c4e2;      // +0xc4e2
    unsigned int unknown_c4e3a : 4;  // +0xc4e3
    unsigned int unknown_c4e3b : 4;
    unsigned int unknown_c4e4 : 6;   // +0xc4e4
    unsigned int unknown_c4e4a : 1;
    unsigned int unknown_c4e4b : 1;
    unsigned char unknown_c4e5;      // +0xc4e5
    unsigned char unknown_c4e6;      // +0xc4e6
    SPlayerLevelData levelData[22];  // +0xc4e8
    void TotalReset();
    // Name from its symbol; set from the string "411" at startup. Its startup code rules out a plain int.
    static unsigned int VERSION;
};

// A player's entry in the multiplayer setup; 20 bytes. The name is from InitMultiplayer's symbol, the members' names are
// descriptive.
struct SMPPlayerData {
    unsigned char restartIndex; // +0x00; InitMultiplayer's team, and RestartPlayer's argument.
    signed char bodyIndex;      // +0x01; the character chosen in the menus.
    char name[11];              // +0x02
    unsigned char maxHealth;    // +0x0d; SetHealthMax's value.
    unsigned char unknown_e;
    signed char controllerPort; // +0x0f
    union {
        unsigned char view; // +0x10; the player's part of the split screen.
        struct {
            unsigned int unknown_10 : 8;
            unsigned int bit8 : 1;
            unsigned int bit9 : 1;
            unsigned int bit10 : 1;
            unsigned int bit11 : 1;
            unsigned int bit12 : 1; // The team radar is drawn only while set.
        };
    };
};

// The multiplayer setup in the saved settings. The type and most members' names are descriptive.
struct SMPSetup {
    unsigned char playerCount; // +0x00
    unsigned char weaponSet;   // +0x01
    unsigned char mission;     // +0x02
    unsigned char map;         // +0x03
    unsigned char timeLimit;   // +0x04; in minutes, none when 0.
    unsigned char scoreLimit;  // +0x05; ends the match, none when 0.
    unsigned char bots;        // +0x06
    unsigned char unknown_07;
    // Inferred: the code of Gameloop_SetupControllers shows an accessor.
    SMPPlayerData &Player(int i) { return players[i]; }
    SMPPlayerData players[4];  // +0x08
    union {
        int flags;             // +0x58
        struct {
            unsigned int friendlyFire : 1;
            unsigned int unknown_58 : 1;    // Tested as 0x40000000: a multiplayer game was set up.
            unsigned int splitQuad : 1;     // Cooperative menu's split choice 2.
            unsigned int splitVertical : 1; // Cooperative menu's split choice 1.
            unsigned int unknown_58_4 : 1;  // Tested as 0x08000000: a cooperative game was set up.
            unsigned int shareHealth : 1;
            unsigned int shareAmmo : 1;
            signed int teams : 1;           // Team deathmatch. ProDG reads this as a signed bit.
        };
    };
};

// Who fills one of the eight places of a multiplayer game; the names are descriptive.
struct SMPBotSlot {
    signed char skin;        // +0x00; the character, or -1 for none.
    unsigned char unknown_1;
    unsigned char unknown_2[2];
    int human;               // +0x04
    unsigned char unknown_8[12];
};

// Named from how Add_MPPlayerKilled counts them.
struct SDMStats {
    int unknown_0;
    int kills;     // +0x04
    int deaths;    // +0x08
    int score;     // +0x0c
    int teamKills; // +0x10
    int unknown_14;
};

// Saved game data the settings object points to; Init reports sizeof as 0x321ec of 0x321f8 reserved.
struct SCoreGameSettings {
    int language;                       // +0x00000
    SPlayerProfile profiles[4];         // +0x00004
    SSaveData saveData;                 // +0x31664
    SPlayerStats levelStats;            // +0x31fb8
    SMPSetup mpSetup;                   // +0x3201c
    SDMStats dmStats[8];                // +0x32078
    int teamScore[2];                   // +0x32138; indexed by team.
    SMPBotSlot botSlots[8];             // +0x32140
    signed char profileIndex[4];        // +0x321e0; indexed by player.
    signed char unknown_321e4;          // +0x321e4
    unsigned char unknown_321e5;
    unsigned char unknown_321e6;
    unsigned char unknown_321e7;
    int wasLastGameSinglePlayer;        // +0x321e8
    void TotalReset();
    void ResetDMStats();
};

// What the stats screen reads; the type name is descriptive, and the original's is not in the symbols.
struct SLevelStatsSummary {
    int objectives;       // +0x00
    int bonusObjectives;  // +0x04
    int shotsFired;       // +0x08
    int hits;             // +0x0c
    int enemiesKilled;    // +0x10
    int hitsTaken;        // +0x14
    int shotLocation[7];  // +0x18; in the order the methods copy them, not EShotLocations order.
};
// Original enum tag; the values are star counts.
enum PerformanceStars { NoStars = 0, OneStar = 1, TwoStars = 2, ThreeStars = 3 };

// Original enum tag; members are descriptive.
enum EShotLocations { ShotLocation0 = 0 };

class CMatrix;
class CVector3;
class CQuaternion;
// CMovieSettings: the per-level movie list. Only its reset fields are named.
class CConfigFile;
class CPlayerObject;
class CMovieSettings {
  public:
    bool movieLoad;             // +0x000; the fields are named by their game.cfg keys.
    int movieMemory;            // +0x004
    char introMovie[64];        // +0x008
    char introText[64];
    char introTime[64];
    char outroMovie[64];
    char outroText[64];
    char outroTime[64];
    char creditsMovie[64];
    char creditsText[64];
    char creditsTime[64];
    char historicalMovie[64];
    char historicalText[64];
    char historicalTime[64];
    char letterMovie[64];
    char letterText[64];
    char letterTime[64];
    char movieFont[64];         // +0x3c8
    char movieBack[64];         // +0x408
    CMovieSettings();
    void Reset();
    void Load(CConfigFile &, int, int);
    void LoadSection(CConfigFile &, const char *);
};

// Member view of the game-settings singleton.
class CWeapon;
class IMovingSceneNode;
// A controller button and the game event it sends.
struct KEYMAP {
    unsigned short key;
    unsigned short event;
};
enum ELanguages { LanguageUnknown0 = 0 };
#include "SoundMode.h"
class CGameSettings {
  public:
    CGameSettings();
    void PerformTotalReset(const char *);
    void PerformTotalReset();
    void Init();
    void SetSkuType(CConfigFile &);
    void InitControllerFromOptions(int);
    void InvalidateSlotBackup();
    void PerformLevelReset();
    void SetPrevMissionAndLevel(unsigned int, unsigned int);
    void SetNextMissionAndLevel(unsigned int, unsigned int, int);
    void SetCurrentMissionAndLevel(unsigned int, unsigned int);
    void Set_Language(ELanguages);
    void ResetCurrentLevelStats();
    void InitCheatsFromOptions();
    void SetPlayersFinishedLevelSuccessfully(int, int);
    int GetPlayersFinishedLevelSuccessfully(int, int);
    void SetCurrentHealth(float, int);
    float GetCurrentHealth(int) const;
    void SetCurrentWeapon(CWeapon *, int);
    int GetCurrentWeapon(int &, int);
    void SetCurrentAmmo(int, unsigned int, unsigned int, int);
    void GetCurrentAmmo(int, unsigned int &, unsigned int &, int) const;
    void SetIfCurrentWeaponSelectable(int, bool, int);
    int GetIfCurrentWeaponSelectable(int, int) const;
    void SetPlayersFinishedLevelHealth(int, int, float);
    void ActivateCheatNamed_All();
    void ActivateCheatNamed_Unlock();
    void ActivateCheatNamed_BeatTheLevel();
    void ActivateCheatNamed_HugeArms();
    void AddMedal(int);
    void DoBeatTheLevelDuties(int);
    void CalculateLevelStats();
    SLevelStatsSummary GetLevelStats() const;
    SLevelStatsSummary GetTotalStatsForLevel() const;
    void CalculateCumulativeStats();
    int CalculatePerformanceRating(PerformanceStars &, PerformanceStars &, PerformanceStars &);
    void ResetLevelTimer();
    void UpdateLevelTimer(CPlayerObject *, unsigned int);
    void SaveData();
    void LoadData();
    void SetControllerButtons(int, int, short *, int);
    void GetControllerButtons(int, int, short *, int);
    void CopyNameIntoSettings(const char *, int);
    char *GetNameFromSettings(int);
    int Get_PlayerControllerSetting(int);
    void InitHUDFromOptions(int);
    void InitAudioFromOptions(int, bool);
    void ButtonArrayToKeymap(short *, KEYMAP *);
    int GetSoundModeValue(int);
    void SetSoundModeValue(int, ESoundMode);
    bool CurrentLevelIsShell() const;
    void BindKeyToEvent(KEYMAP *, unsigned short, unsigned short);
    void SetUpButtonConfig(int, short *);
    int PlayerLevelDataIndex(int, int);
    void RestoreSaveData(unsigned int, unsigned int);
    void RestoreSaveData();
    void RestoreLevelStartData();
    void RestoreSerializedData();
    void StoreSaveData(unsigned int, unsigned int);
    void RestoreSlotBackup();
    void RememberProfileDevices();
    void RestoreProfileDevices();
    void RestoreLevelAudio();
    void RestoreCoreLevelStats();
    void StoreSaveData(bool);
    void Validate();
    SSaveData *GetSaveData(unsigned int, unsigned int) const;
    void SetCurrentCompartmentID(unsigned int, int);
    int GetCurrentCompartmentID(unsigned int) const;
    int GetCurrentOneShotBankID();
    int GetCurrentSavePointID() const;
    int HasBeenUnlocked(int) const;
    void UnlockLevel(int, bool);
    void Set_currentDifficulty(unsigned char);
    int HasCheat(int) const;
    int IsCheatActive(int) const;
    void ActivateCheat(int, bool);
    int Get_currentDifficulty() const;
    int GetProfilesCRCValue();
    int GetProfileIndexFromPlayerID(int);
    int GetPlayerIDFromProfileIndex(int);
    int WasLastGameSinglePlayer();
    SPlayerProfile *GetProfile(unsigned int);
    void PerformSavePointResponse();
    void InitializeFinishedLevelData(int);

    SCoreGameSettings *profile; // +0x000
    int profileDevice[4];       // +0x004; RememberProfileDevices' copy.
    int nextMission;            // +0x014
    int nextLevel;              // +0x018
    const char *languageCode;   // +0x01c
    int languageIndex;          // +0x020
    int loadedData;             // +0x024; from the loader's +0x54.
    unsigned char unknown_28[0xa8 - 0x28];
    int unknown_a8; // Read as a copy by the pop-up message handler. Set to 1 by the constructor and total reset.
    int unknown_ac;
    int skuType; // Index of the sku key's value in game.cfg, 0 "us". Compared with 1 before the language is used for loading screens.
    int slotBackupSlot;         // +0x0b4
    int slotBackupPlayer;       // +0x0b8
    int serializeMode;          // +0x0bc; 1 or 3 write, 2 reads.
    int savePointPending;       // +0x0c0
    int savePointSoft;          // +0x0c4
    SSaveData levelStartData;   // +0x0c8
    int slotBackupValid;        // +0xa1c
    SSaveData slotBackup;       // +0xa20
    CMovieSettings movies;      // +0x1374
    int SerializingIn() const;
    int SerializingOut() const;
    void SerializeDelta(const CMatrix &, CMatrix &);
    void SerializeValue(unsigned int &, unsigned int);
    void SerializeValue(int &, unsigned int);
    void SerializeValue(unsigned char &);
    void SerializeValue(bool &);
    void SerializeValue(float &);
    void SerializeValue(CVector3 &);
    void SerializeValue(CQuaternion &);
    void AddCheat(int);
    void RegisterSavePoint(int, bool);
    void TriggerSavePointResponse(int, bool);
    int HasMedal(int) const;
    void Set_shotsFired(unsigned int, bool);
    void Set_hits(unsigned int, bool);
    void Set_hitsTaken(unsigned int, bool);
    void Set_enemiesKilled(unsigned int, bool);
    void Set_shotLocation(unsigned int, EShotLocations, bool);
    void Add_MPPlayerKilled(IMovingSceneNode *, IMovingSceneNode *);
};
extern CGameSettings g_GameSettings;

// Scoped view of the cheat state; only the replay-item unlock at +0x34 is named.
// bool is a word on this target; HandlerBonusOptions shows these are bools.
class CShippingCheats {
  public:
    bool invincible; // Tested by CPlayerObject::IsInvincible; name inferred.
    bool infiniteAmmo; // +4; CWeapon::Update refills an empty reserve. Name from Frontline.
    bool unknown_8;
    bool unknown_c;
    float unknown_10;
    bool unknown_14;
    bool unknown_18;
    bool keepGrenadeSpeed; // +0x1c; name from Frontline.
    bool oneShotKillsEnemies; // +0x20; a soldier's bullet damage becomes 1000. Descriptive.
    bool headShotsOnly;       // +0x24; name from Frontline.
    bool oneHitKills; // +0x28; damage becomes 1000 in CExplosion::Visit. Name from Frontline.
    bool unknown_2c;
    bool hugeArms; // +0x30; set by ActivateCheatNamed_HugeArms.
    bool allReplayItems;
    CShippingCheats() { Reset(); }
    void Reset() {
        invincible = false;
        infiniteAmmo = false;
        unknown_8 = false;
        unknown_c = false;
        unknown_10 = 0.0f;
        unknown_14 = false;
        unknown_18 = false;
        keepGrenadeSpeed = false;
        headShotsOnly = false;
        oneHitKills = false;
        oneShotKillsEnemies = false;
        unknown_2c = false;
        hugeArms = false;
        allReplayItems = false;
    }
};
extern CShippingCheats g_cheats;

// Inline in the original: replay item 0 is always included in the mask.
inline bool CurrentRecordHasReplayItem(int item) {
    return (g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].replayItems & ((1 << item) | 1)) != 0;
}

// Observed field of the 0x14-byte game-flow global.
struct GameFlowView {
    GameFlowView() : unknown_0(0), levelIsShell(false), levelEnding(0), startingMP(false), unknown_10(0) {}
    int unknown_0;
    bool levelIsShell; // +0x4; Init stores CurrentLevelIsShell.
    int levelEnding; // +0x8; set by BIFunc_EndLevel and CPauseMenu::RestartLevel.
    bool startingMP; // +0xc; set by SetStartMPDataFromShell and by the pause menu when quitting to the shell. Name inferred and doubtful.
    int unknown_10; // +0x10; set by HandlerLoadGame::OnAccept when the level is unchanged.
};
extern GameFlowView g_GameFlow;

// Screens update the setup through a pointer to it, which their code shows.
inline SMPSetup *MPSetup() { return &g_GameSettings.profile->mpSetup; }
#endif
