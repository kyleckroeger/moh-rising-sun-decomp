// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include <stdio.h>
#include <string.h>
#include "handlers/MPMenuSetup.h"
#include "GameSettingsViews.h"
#include "GameSettings.h"

struct MPProfileName {
    char name[12];
    int suffix;
};
int HandlerMPGameOptions::mBalanceOnce = 0;
MPProfileName Names[4];
int validProNames = 0;
char temp[11];

char *GetName(int index) {
    if ((unsigned int)index > 3) return 0;
    if (Names[index].suffix) {
        if (strlen(Names[index].name) > 8) {
            strncpy(temp, Names[index].name, 8);
            temp[8] = '-';
            temp[9] = '0' + Names[index].suffix;
            temp[10] = 0;
            return temp;
        } else {
            sprintf(temp, "%s-%d", Names[index].name, Names[index].suffix);
            return temp;
        }
    }
    return Names[index].name;
}

void AddName(char *name) {
    if (validProNames > 3) return;
    int suffix = 0;
    for (int i = 0; i < validProNames; ++i) {
        if (!strcmp(Names[i].name, name)) {
            if (!Names[i].suffix) Names[i].suffix = 1;
            suffix = Names[i].suffix + 1;
        }
    }
    strcpy(Names[validProNames].name, name);
    Names[validProNames].suffix = suffix;
    ++validProNames;
}

// One player of the block; name inferred.
static inline MenuPlayer &Player(int i) { return Players()[i]; }
void HandlerMPGameOptions::BalanceTeam() {
    int first = 0, second = 0;
    int i, count = g_GameSettings.profile->unknown_3201c[0];
    MenuPlayer *player = Players();
    for (i = 0; i < count; ++i) {
        if (player[i].team) ++second;
        else ++first;
    }
    if (count == 1) return;
    if (count == 2 && first > 0 && second > 0) return;
    if (count == 3 && first > 0 && second > 0) return;
    if (count == 4 && first == 2 && second == 2) return;
    int delta = first - second, moves;
    int skin;
    if (delta < 0) {
        skin = 6;
        delta = -delta;
    } else skin = 25;
    moves = delta / 2;
    for (i = 0; i < g_GameSettings.profile->unknown_3201c[0]; ++i) {
        if (skin == 6) {
            if (Player(i).team == 1) {
                Player(i).skin = skin;
                Player(i).team = 0;
                if (--moves <= 0) return;
            }
        } else if (Player(i).team == 0) {
            Player(i).skin = skin;
            Player(i).team = 1;
            if (--moves <= 0) return;
        }
    }
}

// Player data starts eight bytes into the shared menu settings block.
static inline SMPPlayerData *PlayerData(int player) {
    return (SMPPlayerData *)((char *)MPSetup() + 8 + player * sizeof(MenuPlayer));
}

// Single-pass scopes preserve ProDG's register lifetimes for the controller
// bit, the human and bot assignments and the final menu refresh.
int HandlerMPGameOptions::Init(const char *) {
    int slot = 0;
    int pad;
    mBalanceOnce = 0;
    if (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer()) {
        const unsigned char saved = g_GameSettings.profile->unknown_321e5;
        int maskBits = g_Shell.mpPlayerCount & ~15;
        g_Shell.mpPlayerCount = maskBits | saved;
        unsigned char count = 0;
        for (int i = 0; i < 4; ++i) {
            if ((signed char)saved & (1 << i)) ++count;
        }
        g_GameSettings.profile->unknown_3201c[0] = count;
    }
    int mask = g_Shell.mpPlayerCount;
    if (shell->inMultiplayer || (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer()))
        package->controlMask = mask;

    bool inShell = g_GameFlow.levelIsShell;
    if (inShell && g_GameSettings.WasLastGameSinglePlayer()) {
        SPlayerProfile *profile = g_GameSettings.GetProfile(0);
        g_GameSettings.profile->players[0].scoreLimit = profile->unknown_c4e6;
        g_GameSettings.profile->players[0].unknown_0 = profile->unknown_c4e4;
        MPSetup()->teams = 0;
        g_GameSettings.profile->unknown_3201c[1] = profile->unknown_c4e3b;
        MPSetup()->friendlyFire = profile->unknown_c4e4b;
        validProNames = 0;
        int teamCount[2];
        teamCount[0] = teamCount[1] = 0;
        int player = 0;
        for (int index = 0; index < 4; ++index) {
            int bit = 1 << index;
            if (mask & bit) {
                AddName(g_GameSettings.GetProfile(player)->name);
                ++player;
            }
        }
        g_GameSettings.profile->players[0].unknown_2[0] = 0;
        player = 0;
        for (slot = 0; slot < 8; ++slot) {
            for (pad = 0; pad < 4; ++pad) {
                int bit;
                do {
                    bit = 1 << pad;
                } while (false);
                if (mask & bit) {
                    do {
                        SPlayerProfile *selected = g_GameSettings.GetProfile(player);
                        Players()[player].skin = selected->unknown_c4e5 % 15;
                        Players()[player].team = selected->unknown_c4e5 >= 15;
                        strcpy(PlayerData(player)->name, GetName(player));
                        ++player;
                        // The second team check survives the name copy. Only
                        // the comparison remains of this inferred tally.
                        if (selected->unknown_c4e5 >= 15)
                            ++teamCount[1];
                        else
                            ++teamCount[0];
                        mask &= ~(1 << pad);
                        Slots()[slot].human = 1;
                    } while (false);
                    break;
                }
            }
            do {
                if (pad > 3) {
                    if (slot < 2) {
                        ++MPSetup()->bots;
                        Slots()[slot].human = 0;
                        if (g_GameSettings.profile->entries[0].data.restartIndex)
                            Slots()[slot].skin = 6;
                        else
                            Slots()[slot].skin = 25;
                    } else {
                        Slots()[slot].skin = -1;
                    }
                }
            } while (false);
        }
        mapIndex = 1;
    } else {
        mapIndex = g_GameSettings.profile->unknown_3201c[3];
        MPSetup()->teams = (signed char)g_GameSettings.profile->unknown_321e6;
    }
    g_GameSettings.SetNextMissionAndLevel(2, mapIndex, 0);
    SetObjectListIndex("MAP", mapIndex);
    SetObjectListIndex("LevelPics", mapIndex);
    SetObjectListIndex("WeaponSet", g_GameSettings.profile->unknown_3201c[1]);
    SetObjectListIndex("WeapFam", g_GameSettings.profile->unknown_3201c[1]);
    SetScript(package, "TimeLimitText", "Show");
    SetScript(package, "KillLimitText", "Show");
    SetScript(package, "EliminationOffText", "Show");
    SetScript(package, "AlwaysRunOffText", "Show");
    if (g_GameSettings.profile->friendlyFire) SetScript(package, "FFOn", "Show");
    else SetScript(package, "FFOff", "Show");
    killLimit = (FEString *)package->FindObjectByName("KillLimitText");
    timeLimit = (FEString *)package->FindObjectByName("TimeLimitText");
    do {
        if (!MPSetup()->timeLimit)
            MPSetup()->timeLimit = 15;
        SetOptionsProperties();
    } while (false);
    return 0;
}

enum GcSwapDiscsMode { GcSwapDiscsMode0 = 0 };
int LevelExistsOnCurrentDisc(int, int);
int SwapDiscs(GcSwapDiscsMode);

int HandlerMPGameOptions::HandleEvent(unsigned int event, FEObject *, unsigned long value) {
    int direction = 0;
    static unsigned int sEnableInputs = FEHashUpper("Enable_All_Inputs");
    if (event == FEHashUpper("Start Multiplayer")) {
        int failed = 0;
        if (!LevelExistsOnCurrentDisc(2, mapIndex)) failed = SwapDiscs((GcSwapDiscsMode)1);
        if (!failed) {
            g_GameSettings.SetNextMissionAndLevel(2, mapIndex, 0);
            MPSetup()->flags |= 0x40000000;
            g_GameSettings.profile->unknown_3201c[2] = 2;
            g_GameSettings.profile->unknown_3201c[3] = mapIndex;
            g_GameFlow.startingMP = 1;
            g_GameSettings.profile->unknown_321e6 = g_GameSettings.profile->teams;
            g_GameSettings.profile->unknown_321e5 = g_Shell.mpPlayerCount;
        } else engine->QueueMessage(sEnableInputs, 0, 0, (FEObject *)-2, 0);
    } else if (event == FEHashUpper("Goto Controller Layout") || event == FEHashUpper("Goto Controller Options")) {
        int slot = 0;
        unsigned char players = g_Shell.mpPlayerCount;
        int i = 0;
        for (i = 0; i < 4; ++i) {
            unsigned int bit = 1 << i;
            if (players & bit) {
                if (value & bit) {
                    g_Shell.coopPausePlayer = slot;
                    break;
                }
                ++slot;
            }
        }
    } else if (event == FEHashUpper("Pad_Back")) {
        if (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer())
            engine->QueueMessage(FEHashUpper("Launch Main Menu"), 0, package, (FEObject *)-3, 0);
        else
            engine->QueueMessage(FEHashUpper("Launch 4Way Split"), 0, package, (FEObject *)-3, 0);
    }
    if (event == FEHashUpper("Pad_Left")) direction = -1;
    else if (event == FEHashUpper("Pad_Right")) direction = 1;

    if (direction) {
        FEObject *button = package->currentButton;
        if (button->hash == FEHashUpper("MapSelectionButton")) {
            g_Shell.PlayShellSound((EShellSoundType)1);
            if (direction > 0) {
                SetNextObjectListIndex("MAP");
                SetNextObjectListIndex("LevelPics");
            } else {
                SetPrevObjectListIndex("MAP");
                SetPrevObjectListIndex("LevelPics");
            }
            mapIndex = GetObjectListIndex("MAP");
        } else if (button->hash == FEHashUpper("WeaponSelectionButton")) {
            g_Shell.PlayShellSound((EShellSoundType)1);
            if (direction > 0) {
                SetNextObjectListIndex("WeaponSet");
                SetNextObjectListIndex("WeapFam");
                if (GetObjectListIndex("WeaponSet") == 9) {
                    SetNextObjectListIndex("WeaponSet");
                    SetNextObjectListIndex("WeapFam");
                }
            } else {
                SetPrevObjectListIndex("WeaponSet");
                SetPrevObjectListIndex("WeapFam");
                if (GetObjectListIndex("WeaponSet") == 9) {
                    SetPrevObjectListIndex("WeaponSet");
                    SetPrevObjectListIndex("WeapFam");
                }
            }
            MPSetup()->weaponSet = GetObjectListIndex("WeaponSet");
        } else if (button->hash == FEHashUpper("TimeSelectionButton")) {
            g_Shell.PlayShellSound((EShellSoundType)1);
            if (MPSetup()->timeLimit == 5 && direction < 0) MPSetup()->timeLimit = 60;
            else {
                MPSetup()->timeLimit += direction * 5;
                if (MPSetup()->timeLimit > 60) MPSetup()->timeLimit = 5;
            }
        } else if (button->hash == FEHashUpper("KillSelectionButton")) {
            g_Shell.PlayShellSound((EShellSoundType)1);
            if (MPSetup()->scoreLimit == 0 && direction < 0) MPSetup()->scoreLimit = 255;
            else if (MPSetup()->scoreLimit == 255 && direction > 0) MPSetup()->scoreLimit = 0;
            else if (MPSetup()->scoreLimit < 10 || (MPSetup()->scoreLimit == 10 && direction < 0))
                MPSetup()->scoreLimit += direction;
            else MPSetup()->scoreLimit += direction * 5;
        } else if (button->hash == FEHashUpper("FFSelectionButton")) {
            g_Shell.PlayShellSound((EShellSoundType)1);
            MPSetup()->friendlyFire = !MPSetup()->friendlyFire;
        } else if (button->hash == FEHashUpper("GameTypeButton")) {
            g_Shell.PlayShellSound((EShellSoundType)1);
            MPSetup()->teams = !MPSetup()->teams;
            if (g_GameSettings.profile->teams && !mBalanceOnce) {
                mBalanceOnce = 1;
                BalanceTeam();
            }
        } else printf("Unknown controller option '%s'!\n", button->name);
    }
    SetOptionsProperties();
    return 0;
}

static inline void UpdateNumber(FEString *field, const char *value) {
    field->text = value;
    field->flags |= 0x400000;
}

void HandlerMPGameOptions::SetOptionsProperties() {
    char text[8];
    if (!g_GameSettings.profile->players[0].scoreLimit) {
        SetScript(package, "KillLimitUnlimitedText", "Show");
        SetScript(package, "KillLimitText", "Hide");
    } else {
        SetScript(package, "KillLimitUnlimitedText", "Hide");
        SetScript(package, "KillLimitText", "Show");
        sprintf(text, "%i", g_GameSettings.profile->players[0].scoreLimit);
        UpdateNumber(killLimit, text);
        killLimit->flags |= 0x400000;
    }
    if (!g_GameSettings.profile->players[0].unknown_0) {
        SetScript(package, "TimeLimitUnlimitedText", "Show");
        SetScript(package, "TimeLimitText", "Hide");
        SetScript(package, "MinutesText", "Hide");
    } else {
        SetScript(package, "TimeLimitUnlimitedText", "Hide");
        SetScript(package, "TimeLimitText", "Show");
        SetScript(package, "MinutesText", "Show");
        // The target assigns the kill limit first, then overwrites it below.
        sprintf(text, "%i", g_GameSettings.profile->players[0].scoreLimit);
        UpdateNumber(timeLimit, text);
        timeLimit->flags |= 0x400000;
    }
    sprintf(text, "%i", g_GameSettings.profile->players[0].unknown_0);
    UpdateNumber(timeLimit, text);
    timeLimit->flags |= 0x400000;
    if (g_GameSettings.profile->friendlyFire) {
        SetScript(package, "FFOn", "Show");
        SetScript(package, "FFOff", "Hide");
    } else {
        SetScript(package, "FFOn", "Hide");
        SetScript(package, "FFOff", "Show");
    }
    if (g_Shell.inMultiplayer) {
        if (g_GameSettings.profile->teams) {
            SetScript(package, "TeamDeathmatch", "Show");
            SetScript(package, "FreeForAll", "Hide");
        } else {
            SetScript(package, "TeamDeathmatch", "Hide");
            SetScript(package, "FreeForAll", "Show");
        }
    }
}

int HandlerMPGameGlobalOptions::Init(const char *name) {
    SPlayerProfile *profile = g_GameSettings.GetProfile(0);
    FEString *object = (FEString *)package->FindObjectByName("ProfileName");
    object->text = profile->name;
    object->flags |= 0x400000;
    character = profile->unknown_c4e5;
    SetObjectListIndex("Character", character + 1);
    SetObjectListIndex("CharPic", character + 1);
    HandlerMPGameOptions::Init(name);
    return 0;
}

int HandlerMPGameGlobalOptions::HandleEvent(unsigned int event, FEObject *, unsigned long value) {
    int direction = 0;
    if (event == FEHashUpper("Save Profile")) {
        SPlayerProfile *profile = g_GameSettings.GetProfile(0);
        profile->unknown_c4e4b = g_GameSettings.profile->friendlyFire;
        profile->unknown_c4e4a = g_GameSettings.profile->teams;
        profile->unknown_c4e6 = g_GameSettings.profile->players[0].scoreLimit;
        profile->unknown_c4e5 = character;
        profile->unknown_c4e4 = g_GameSettings.profile->players[0].unknown_0;
        profile->unknown_c4e3b = g_GameSettings.profile->unknown_3201c[1];
        engine->QueueMessage(FEHashUpper("Launch Global Options"), 0, package, (FEObject *)-3, 0);
    } else if (event == FEHashUpper("Pad_Back")) {
        engine->QueueMessage(FEHashUpper("Launch Global Options"), 0, package, (FEObject *)-3, 0);
    } else {
        if (event == FEHashUpper("Pad_Left")) {
            direction = -1;
        } else if (event == FEHashUpper("Pad_Right")) {
            direction = 1;
        }
        if (direction) {
            FEObject *button = package->currentButton;
            if (button->hash == FEHashUpper("CharacterSelectionButton")) {
                if (direction > 0) {
                    SetNextObjectListIndex("Character");
                    HandlerMPBots::ValidateSkin("Character", -1, this, 1);
                } else {
                    SetPrevObjectListIndex("Character");
                    HandlerMPBots::ValidateSkin("Character", -1, this, -1);
                }
                SetObjectListIndex("CharPic", GetObjectListIndex("Character"));
                character = GetObjectListIndex("Character") - 1;
                g_Shell.PlayShellSound((EShellSoundType)1);
            } else HandlerMPGameOptions::HandleEvent(event, button, value);
        }
    }
    return 0;
}
