// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-bots.md.
#ifdef DECOMP_COMPARE
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "FEngine.h"
#include "FEColor.h"
#include "PlacementNew.h"
#include <stdio.h>

struct MPBotBox {
    signed char owner, bot, skin, team;
};
extern MPBotBox PlayerBoxes[4][3];
extern char temp[64];
extern char temp2[64];
extern int MoveMe(int, int, int, int);

// Counts and the first player share the +0x3201c base. Each player and slot has a 20-byte stride.
struct BotPlayer {
    unsigned char unknown00[8];
    signed char team;
    signed char skin;
    unsigned char unknown0a[10];
};
struct BotEntry {
    signed char skin;
    int human;
    unsigned char unknown08[12];
};
struct BotOptions {
    unsigned char players;
    unsigned char unknown01[5];
    unsigned char bots;
    unsigned char unknown07;
};
static inline BotOptions *Options() { return (BotOptions *)g_GameSettings.profile->unknown_3201c; }
static inline BotPlayer *Players() { return (BotPlayer *)Options(); }
static inline BotEntry *Slots() { return (BotEntry *)g_GameSettings.profile->table_32140; }

int HandlerMPBots::Init(const char *) {
    savedBots = Options()->bots;
    savedPlayers = Options()->players;
    for (int i = 0; i < 4; ++i) {
        savedSkins[i].team = Players()[i].team;
        savedSkins[i].skin = Players()[i].skin;
    }
    for (int i = 0; i < 8; ++i) {
        savedSlots[i].skin = Slots()[i].skin;
        savedSlots[i].human = Slots()[i].human;
    }
    HandlerMPGameOptions::mBalanceOnce = 1;
    signed char mask = g_Shell.mpPlayerCount;
    int human = 0;
    for (int i = 0; i < 8; ++i) {
        int pad;
        for (pad = 0; pad < 4; ++pad) {
            int bit = 1 << pad;
            if (mask & bit) {
                engine->QueuePackagePush("MPBotArrows.fng", package, bit);
                sprintf(temp, "PlayerText%d", i);
                SetScript(package, FEHashUpper(temp), "Show");
                PlayerBoxes[i % 4][i / 4].bot = 0;
                PlayerBoxes[i % 4][i / 4].skin = Players()[human].skin % 15 + 1;
                PlayerBoxes[i % 4][i / 4].team = Players()[human].team;
                mask &= ~bit;
                ++human;
                break;
            }
        }
        if (pad > 3) {
            if (i < 4) {
                sprintf(temp, "PlayerText%d", i + 8);
                SetScript(package, FEHashUpper(temp), "Show");
            }
            PlayerBoxes[i % 4][i / 4].bot = 1;
            if (Slots()[i].skin == -1)
                PlayerBoxes[i % 4][i / 4].skin = 16;
            else
                PlayerBoxes[i % 4][i / 4].skin = Slots()[i].skin % 15 + 1;
            PlayerBoxes[i % 4][i / 4].team = (signed char)g_GameSettings.profile->table_32140[i].unknown_0 > 14;
        }
        if (PlayerBoxes[i % 4][i / 4].team) {
            if (i < human)
                sprintf(temp, "Japanese%cN", 'A' + (signed char)i);
            else
                sprintf(temp, "Japanese%c", 'A' + (signed char)i);
            SetObjectListIndex(temp, PlayerBoxes[i % 4][i / 4].skin);
            ValidateSkin(temp, 1, this, 0);
        } else {
            if (i < human)
                sprintf(temp, "American%cN", 'A' + (signed char)i);
            else
                sprintf(temp, "American%c", 'A' + (signed char)i);
            SetObjectListIndex(temp, PlayerBoxes[i % 4][i / 4].skin);
            ValidateSkin(temp, 0, this, 0);
        }
        sprintf(temp, "Flag%c", 'A' + (signed char)i);
        SetObjectListIndex(temp, PlayerBoxes[i % 4][i / 4].team + 1);
        PlayerBoxes[i % 4][i / 4].owner = 0;
    }
    for (int i = 0; i < 4; ++i) {
        PlayerBoxes[i][2].owner = 0;
        PlayerBoxes[i][2].bot = 0;
        PlayerBoxes[i][2].skin = 0;
        PlayerBoxes[i][2].team = 0;
    }
    SetOptionsProperties();
    return 0;
}

// Keep the three linked helpers here for the original literal pool and call sites.
int HandlerMPBots::WhichFlag(int index) {
    sprintf(temp, "Flag%c1", 'A' + (signed char)index);
    FEObject *flag = package->FindObjectByName(temp);
    if (flag && flag->currentScript->hash == FEHashUpper("Show"))
        return 0;
    return 1;
}

// Twelve-byte records in this file's private skinLock table; member names inferred.
struct FESkinLockEntry { int cheat, skin, team; };
extern FESkinLockEntry skinLock[];
extern int NumLockSkins;
int HandlerMPBots::IsSkinUnlocked(int skin, int team) {
    for (int i = 0; i < NumLockSkins; ++i) {
        if (team == -1) {
            int index = skinLock[i].skin;
            if (skinLock[i].team == 1) index += 15;
            if (index == skin) return g_GameSettings.HasCheat(skinLock[i].cheat);
        } else if (skinLock[i].skin == skin && skinLock[i].team == team)
            return g_GameSettings.HasCheat(skinLock[i].cheat);
    }
    return 1;
}

void HandlerMPBots::ValidateSkin(char *list, int team, PackageHandler *handler, int direction) {
    int index = handler->GetObjectListIndex(list);
    while (!IsSkinUnlocked(index, team)) {
        if (direction < 0) {
            handler->SetPrevObjectListIndex(list);
            index = handler->GetObjectListIndex(list);
        } else {
            handler->SetNextObjectListIndex(list);
            index = handler->GetObjectListIndex(list);
        }
    }
}

static inline bool PreviousTeam(unsigned int event, int i) {
    sprintf(temp, "PTeam%d", i);
    return event == FEHashUpper(temp);
}

static inline void ChangeTeam(HandlerMPBots *menu, int i, int players) {
    if (menu->WhichFlag(i)) {
        if (i < players) sprintf(temp2, "Japanese%cN", 'A' + (signed char)i);
        else sprintf(temp2, "Japanese%c", 'A' + (signed char)i);
        int skin = menu->GetObjectListIndex(temp2);
        if (i < players) sprintf(temp2, "Japanese%cN%d", 'A' + (signed char)i, skin);
        else sprintf(temp2, "Japanese%c%d", 'A' + (signed char)i, skin);
        menu->SetScript(menu->package, FEHashUpper(temp2), "Hide");
        if (i < players) sprintf(temp2, "American%cN", 'A' + (signed char)i);
        else sprintf(temp2, "American%c", 'A' + (signed char)i);
        menu->SetObjectListIndex(temp2, skin);
        menu->ValidateSkin(temp2, 0, menu, 0);
        PlayerBoxes[i % 4][i / 4].team = 0;
        if (i < Options()->players && menu->GetObjectListIndex(temp2) == 16) {
            menu->SetNextObjectListIndex(temp2);
            menu->ValidateSkin(temp2, 0, menu, 0);
        }
    } else {
        if (i < players) sprintf(temp2, "American%cN", 'A' + (signed char)i);
        else sprintf(temp2, "American%c", 'A' + (signed char)i);
        int skin = menu->GetObjectListIndex(temp2);
        if (i < players) sprintf(temp2, "American%cN%d", 'A' + (signed char)i, skin);
        else sprintf(temp2, "American%c%d", 'A' + (signed char)i, skin);
        menu->SetScript(menu->package, FEHashUpper(temp2), "Hide");
        if (i < players) sprintf(temp2, "Japanese%cN", 'A' + (signed char)i);
        else sprintf(temp2, "Japanese%c", 'A' + (signed char)i);
        menu->SetObjectListIndex(temp2, skin);
        menu->ValidateSkin(temp2, 1, menu, 0);
        PlayerBoxes[i % 4][i / 4].team = 1;
        if (i < Options()->players && menu->GetObjectListIndex(temp2) == 16) {
            menu->SetNextObjectListIndex(temp2);
            menu->ValidateSkin(temp2, 1, menu, 0);
        }
    }
    PlayerBoxes[i % 4][i / 4].skin = menu->GetObjectListIndex(temp2);
    sprintf(temp2, "Flag%c", 'A' + i);
}

int HandlerMPBots::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    int players = Options()->players;
    int changed = 0;
    int i;
    for (i = 0; i < 8; ++i) {
        if (PreviousTeam(event, i)) {
            ChangeTeam(this, i, players);
            SetPrevObjectListIndex(temp2);
            changed = 1;
            break;
        }
        sprintf(temp, "NTeam%d", i);
        if (event == FEHashUpper(temp)) {
            ChangeTeam(this, i, players);
            SetNextObjectListIndex(temp2);
            changed = 1;
            break;
        }
    }
    if (i > 7) {
        for (i = 0; i < 8; ++i) {
            sprintf(temp, "PChar%d", i);
            if (event == FEHashUpper(temp)) {
                int team = WhichFlag(i);
                if (team) {
                    if (i < players) sprintf(temp2, "Japanese%cN", 'A' + (signed char)i);
                    else sprintf(temp2, "Japanese%c", 'A' + (signed char)i);
                } else {
                    if (i < players) sprintf(temp2, "American%cN", 'A' + (signed char)i);
                    else sprintf(temp2, "American%c", 'A' + (signed char)i);
                }
                SetPrevObjectListIndex(temp2);
                ValidateSkin(temp2, team, this, -1);
                if (i < Options()->players && GetObjectListIndex(temp2) == 16) {
                    SetPrevObjectListIndex(temp2);
                    ValidateSkin(temp2, team, this, -1);
                }
                PlayerBoxes[i % 4][i / 4].skin = GetObjectListIndex(temp2);
                changed = 1;
                break;
            }
            sprintf(temp, "NChar%d", i);
            if (event == FEHashUpper(temp)) {
                int team = WhichFlag(i);
                if (team) {
                    if (i < players) sprintf(temp2, "Japanese%cN", 'A' + (signed char)i);
                    else sprintf(temp2, "Japanese%c", 'A' + (signed char)i);
                } else {
                    if (i < players) sprintf(temp2, "American%cN", 'A' + (signed char)i);
                    else sprintf(temp2, "American%c", 'A' + (signed char)i);
                }
                SetNextObjectListIndex(temp2);
                ValidateSkin(temp2, team, this, 0);
                if (i < Options()->players && GetObjectListIndex(temp2) == 16) {
                    SetNextObjectListIndex(temp2);
                    ValidateSkin(temp2, team, this, 0);
                }
                PlayerBoxes[i % 4][i / 4].skin = GetObjectListIndex(temp2);
                changed = 1;
                break;
            }
        }
    }

    if (event == FEHashUpper("MPBot Undo Changes")) {
        Options()->bots = savedBots;
        Options()->players = savedPlayers;
        for (int j = 0; j < 4; ++j) {
            Players()[j].team = savedSkins[j].team;
            Players()[j].skin = savedSkins[j].skin;
        }
        for (int j = 0; j < 8; ++j) {
            Slots()[j].skin = savedSlots[j].skin;
            Slots()[j].human = savedSlots[j].human;
        }
        engine->QueueMessage(FEHashUpper("MPBot Parent Close"), 0, package, (FEObject *)-3, 0);
    }
    if (changed) {
        SetOptionsProperties();
        g_Shell.PlayShellSound((EShellSoundType)10);
    }
    return 0;
}

void HandlerMPBots::SetOptionsProperties() {
    int mask = g_Shell.mpPlayerCount;
    int human = 0;
    Options()->bots = 0;
    Options()->players = 0;
    for (unsigned int y = 0; y < 2; ++y) {
        for (unsigned int x = 0; x < 4; ++x) {
            int index = x + 4 * y;
            if (PlayerBoxes[x][y].bot && PlayerBoxes[x][y].skin != 16) {
                ++Options()->bots;
                Slots()[index].human = 0;
                Slots()[index].skin = PlayerBoxes[x][y].skin + 15 * PlayerBoxes[x][y].team - 1;
            } else {
                Slots()[index].skin = -1;
                if (!PlayerBoxes[x][y].bot) {
                    for (int pad = 0; pad < 4; ++pad) {
                        int bit = 1 << pad;
                        if (mask & bit) {
                            sprintf(temp, "PLAYER_%d", pad + 1);
                            int lang = GetCurrentLanguage();
                            FEWideString *text = g_Shell.localizer->GetString(temp, lang);
                            sprintf(temp, "PlayerText%d", index);
                            FEStringObject *object = (FEStringObject *)package->FindObjectByName(temp);
                            char *name = text->Convert(temp);
                            object->text = name;
                            object->flags |= 0x400000;
                            Slots()[index].human = 1;
                            Slots()[index].skin = Players()[human].skin =
                                PlayerBoxes[x][y].skin + 15 * PlayerBoxes[x][y].team - 1;
                            Players()[human].team = PlayerBoxes[x][y].team;
                            ++Options()->players;
                            mask &= ~bit;
                            ++human;
                            pad = 4; // Consume just one controller per human slot.
                        }
                    }
                }
            }
        }
    }
}

int HandlerMPBotChild::Init(const char *) {
    int mask = g_Shell.mpPlayerCount;
    int number = -1;
    int count = 0;
    for (int i = 0; i < 4; ++i) {
        int bit = 1 << i;
        if (mask & bit) {
            ++count;
            if (package->controlMask & bit) number = count;
        }
    }
    player = number;
    sprintf(temp, "Color%d", number);
    SetScript(package, "ButtonGroup", temp);
    sprintf(temp, "PlayerButton%d", number);
    --number;
    FEObject *button = package->FindObjectByName(temp);
    package->SetCurrentButton(engine, button, false);
    SetScript(package, temp, "NoFlash");
    editing = 0;
    column = number % 4;
    row = number / 4;
    int owner = package->controlMask;
    PlayerBoxes[column][row].owner = owner;
    for (int i = 0; i < 4; ++i) {
        PlayerBoxes[i][2].owner = 0;
        PlayerBoxes[i][2].bot = 0;
        PlayerBoxes[i][2].skin = 0;
        PlayerBoxes[i][2].team = 0;
    }
    return 0;
}

extern FEColor mywhite asm("mywhite.3312");
extern int whiteGuard asm("_.tmp_0.3313");
extern unsigned long readyHash asm("uREADY.3314");
extern int readyGuard asm("_.tmp_1.3315");

int HandlerMPBotChild::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    if (!whiteGuard) {
        new (&mywhite) FEColor(0xffffffff);
        whiteGuard = 1;
    }
    if (!readyGuard) {
        readyHash = FEHashUpper("ReadyButton");
        readyGuard = 1;
    }
    int direction;
    FEObject *button = package->currentButton;
    if (event == FEHashUpper("ToggleEditMode") && button) {
        if (readyHash == button->hash) {
            engine->QueueMessage(FEHashUpper("MPBot Parent Close"), 0, package, (FEObject *)-2, 0);
            g_Shell.PlayShellSound((EShellSoundType)11);
        } else {
            editing ^= 1;
            int sound = 0;
            if (editing) sound = 1;
            g_Shell.PlayShellSound((EShellSoundType)sound);
            if (editing) {
                SetScript(package, button->hash, "Flash");
            } else {
                sprintf(temp, "PlayerButton%d", column + row * 4 + 1);
                button = package->FindObjectByName(temp);
                if (button->currentScript->hash != FEHashUpper("Flash")) {
                    package->SetCurrentButton(engine, button, false);
                    SetScript(package, button->hash, "NoFlash");
                    sprintf(temp, "TeamButton%d", column + row * 4 + 1);
                    button = package->FindObjectByName(temp);
                    SetScript(package, temp, "NoFlashHide");
                } else {
                    SetScript(package, button->hash, "NoFlash");
                }
                sprintf(temp, "Color%d", player);
                SetScript(package, "ButtonGroup", temp);
            }
        }
    } else if (editing) {
        if (event == FEHashUpper("Pad_Down")) direction = 2;
        else if (event == FEHashUpper("Pad_Up")) direction = 1;
        else direction = 0;
        if (direction) {
            sprintf(temp, "PlayerButton%d", column + row * 4 + 1);
            button = package->FindObjectByName(temp);
            if (button) {
                if (button->currentScript->hash == FEHashUpper("Flash")) {
                    SetScript(package, temp, "NoFlashHide");
                    sprintf(temp, "TeamButton%d", column + row * 4 + 1);
                    button = package->FindObjectByName(temp);
                    package->SetCurrentButton(engine, button, false);
                    SetScript(package, temp, "Flash");
                } else {
                    SetScript(package, temp, "Flash");
                    package->SetCurrentButton(engine, button, false);
                    sprintf(temp, "TeamButton%d", column + row * 4 + 1);
                    button = package->FindObjectByName(temp);
                    SetScript(package, temp, "NoFlashHide");
                }
                g_Shell.PlayShellSound((EShellSoundType)10);
            }
        }
    } else {
        if (event == FEHashUpper("Pad_Up")) direction = 1;
        else if (event == FEHashUpper("Pad_Down")) direction = 2;
        else if (event == FEHashUpper("Pad_Left")) direction = 3;
        else if (event == FEHashUpper("Pad_Right")) direction = 4;
        else direction = 0;
        if (direction) {
            int next = MoveMe(package->controlMask, column, row, direction);
            if (next != -1) {
                if (row == 2) {
                    SetScript(package, "ReadyButton", "Hide");
                } else {
                    sprintf(temp, "PlayerButton%d", column + row * 4 + 1);
                    SetScript(package, temp, "NoFlashHide");
                }
                column = next % 4;
                row = next / 4;
                if (row == 2) {
                    SetScript(package, "ReadyButton", "Highlight");
                    button = package->FindObjectByName("ReadyButton");
                    package->SetCurrentButton(engine, button, false);
                } else {
                    sprintf(temp, "PlayerButton%d", column + row * 4 + 1);
                    SetScript(package, temp, "NoFlash");
                    button = package->FindObjectByName(temp);
                    package->SetCurrentButton(engine, button, false);
                }
            }
            g_Shell.PlayShellSound((EShellSoundType)10);
        }
    }
    return 0;
}
#endif
