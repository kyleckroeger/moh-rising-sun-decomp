// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-bots.md.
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

// One player of the block; name inferred.
static inline BotPlayer &Player(int i) { return Players()[i]; }

// Keep the original four-byte string alignment and the two labels shared with the child handler.
static const struct { char text[8]; } Hide __attribute__((section(".rodata.Hide"))) = {"Hide"};
static const struct { char text[16]; } AmericanHuman __attribute__((section(".rodata.options"))) = {"American%cN%d"};
static const struct { char text[16]; } AmericanBot __attribute__((section(".rodata.options"))) = {"American%c%d"};
static const struct { char text[8]; } NonPlayerTeam __attribute__((section(".rodata.options"))) = {"NTeam%d"};
static const struct { char text[8]; } PlayerCharacter __attribute__((section(".rodata.options"))) = {"PChar%d"};
static const struct { char text[8]; } NonPlayerCharacter __attribute__((section(".rodata.options"))) = {"NChar%d"};
static const struct { char text[20]; } UndoChanges __attribute__((section(".rodata.options"))) = {"MPBot Undo Changes"};
static const struct { char text[20]; } MPBotParentClose __attribute__((section(".rodata.MPBotParentClose"))) = {"MPBot Parent Close"};
#ifdef DECOMP_COMPARE
static const struct { char text[12]; } PlayerName __attribute__((section(".rodata.player_name"))) = {"PLAYER_%d"};
static const struct {
    char ColorFormat[8];
    char ButtonGroup[12];
    char PlayerButtonFormat[16];
    char NoFlash[8];
} common __attribute__((section(".rodata.common"))) = {
    "Color%d", "ButtonGroup", "PlayerButton%d", "NoFlash"
};
#endif

int HandlerMPBots::Init(const char *) {
    int i;
    savedBots = Options()->bots;
    savedPlayers = Options()->players;
    for (i = 0; i < 4; ++i) {
        savedSkins[i].team = Players()[i].team;
        savedSkins[i].skin = Players()[i].skin;
    }
    for (i = 0; i < 8; ++i) {
        savedSlots[i].skin = Slots()[i].skin;
        savedSlots[i].human = Slots()[i].human;
    }
    HandlerMPGameOptions::mBalanceOnce = 1;
    int mask = g_Shell.mpPlayerCount;
    int human = 0;
    for (i = 0; i < 8; ++i) {
        int pad;
        for (pad = 0; pad < 4; ++pad) {
            int bit = 1 << pad;
            if (mask & bit) {
                engine->QueuePackagePush("MPBotArrows.fng", package, bit);
                sprintf(temp, "PlayerText%d", i);
                SetScript(package, FEHashUpper(temp), "Show");
                PlayerBoxes[i % 4][i / 4].bot = 0;
                PlayerBoxes[i % 4][i / 4].skin = Player(human).skin % 15 + 1;
                PlayerBoxes[i % 4][i / 4].team = Player(human).team;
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
            PlayerBoxes[i % 4][i / 4].team = Slots()[i].skin > 14 ? 1 : 0;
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
    for (i = 0; i < 4; ++i) {
        PlayerBoxes[i][2].owner = 0;
        PlayerBoxes[i][2].bot = 0;
        PlayerBoxes[i][2].skin = 0;
        PlayerBoxes[i][2].team = 0;
    }
    SetOptionsProperties();
    return 0;
}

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

int HandlerMPBots::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    int players = Options()->players;
    int changed = 0;
    int i;
    int skin;
    for (i = 0; i < 8; ++i) {
        sprintf(temp, "PTeam%d", i);
        if (event == FEHashUpper(temp)) {
            if (WhichFlag(i)) {
                if (i < players) sprintf(temp2, "Japanese%cN", 'A' + (signed char)i);
                else sprintf(temp2, "Japanese%c", 'A' + (signed char)i);
                skin = GetObjectListIndex(temp2);
                if (i < players) sprintf(temp2, "Japanese%cN%d", 'A' + (signed char)i, skin);
                else sprintf(temp2, "Japanese%c%d", 'A' + (signed char)i, skin);
                SetScript(package, FEHashUpper(temp2), Hide.text);
                if (i < players) sprintf(temp2, "American%cN", 'A' + (signed char)i);
                else sprintf(temp2, "American%c", 'A' + (signed char)i);
                SetObjectListIndex(temp2, skin);
                char *list = temp2;
                ValidateSkin(list, 0, this, 0);
                PlayerBoxes[i % 4][i / 4].team = 0;
                if (i < Options()->players && GetObjectListIndex(list) == 16) {
                    SetNextObjectListIndex(list);
                    ValidateSkin(list, 0, this, 0);
                }
                PlayerBoxes[i % 4][i / 4].skin = GetObjectListIndex(temp2);
            } else {
                if (i < players) sprintf(temp2, "American%cN", 'A' + (signed char)i);
                else sprintf(temp2, "American%c", 'A' + (signed char)i);
                skin = GetObjectListIndex(temp2);
                if (i < players) sprintf(temp2, AmericanHuman.text, 'A' + (signed char)i, skin);
                else sprintf(temp2, AmericanBot.text, 'A' + (signed char)i, skin);
                SetScript(package, FEHashUpper(temp2), Hide.text);
                if (i < players) sprintf(temp2, "Japanese%cN", 'A' + (signed char)i);
                else sprintf(temp2, "Japanese%c", 'A' + (signed char)i);
                SetObjectListIndex(temp2, skin);
                char *list = temp2;
                ValidateSkin(list, 1, this, 0);
                PlayerBoxes[i % 4][i / 4].team = 1;
                if (i < Options()->players && GetObjectListIndex(list) == 16) {
                    SetNextObjectListIndex(list);
                    ValidateSkin(list, 1, this, 0);
                }
                PlayerBoxes[i % 4][i / 4].skin = GetObjectListIndex(temp2);
            }
            sprintf(temp2, "Flag%c", 'A' + (signed char)i);
            SetPrevObjectListIndex(temp2);
            changed = 1;
            break;
        }
        sprintf(temp, NonPlayerTeam.text, i);
        if (event == FEHashUpper(temp)) {
            if (WhichFlag(i)) {
                if (i < players) sprintf(temp2, "Japanese%cN", 'A' + (signed char)i);
                else sprintf(temp2, "Japanese%c", 'A' + (signed char)i);
                skin = GetObjectListIndex(temp2);
                if (i < players) sprintf(temp2, "Japanese%cN%d", 'A' + (signed char)i, skin);
                else sprintf(temp2, "Japanese%c%d", 'A' + (signed char)i, skin);
                SetScript(package, FEHashUpper(temp2), Hide.text);
                if (i < players) sprintf(temp2, "American%cN", 'A' + (signed char)i);
                else sprintf(temp2, "American%c", 'A' + (signed char)i);
                SetObjectListIndex(temp2, skin);
                char *list = temp2;
                ValidateSkin(list, 0, this, 0);
                PlayerBoxes[i % 4][i / 4].team = 0;
                if (i < Options()->players && GetObjectListIndex(list) == 16) {
                    SetNextObjectListIndex(list);
                    ValidateSkin(list, 0, this, 0);
                }
                PlayerBoxes[i % 4][i / 4].skin = GetObjectListIndex(temp2);
            } else {
                if (i < players) sprintf(temp2, "American%cN", 'A' + (signed char)i);
                else sprintf(temp2, "American%c", 'A' + (signed char)i);
                skin = GetObjectListIndex(temp2);
                if (i < players) sprintf(temp2, AmericanHuman.text, 'A' + (signed char)i, skin);
                else sprintf(temp2, AmericanBot.text, 'A' + (signed char)i, skin);
                SetScript(package, FEHashUpper(temp2), Hide.text);
                if (i < players) sprintf(temp2, "Japanese%cN", 'A' + (signed char)i);
                else sprintf(temp2, "Japanese%c", 'A' + (signed char)i);
                SetObjectListIndex(temp2, skin);
                char *list = temp2;
                ValidateSkin(list, 1, this, 0);
                PlayerBoxes[i % 4][i / 4].team = 1;
                if (i < Options()->players && GetObjectListIndex(list) == 16) {
                    SetNextObjectListIndex(list);
                    ValidateSkin(list, 1, this, 0);
                }
                PlayerBoxes[i % 4][i / 4].skin = GetObjectListIndex(temp2);
            }
            sprintf(temp2, "Flag%c", 'A' + (signed char)i);
            SetNextObjectListIndex(temp2);
            changed = 1;
            break;
        }
    }
    if (i > 7) {
        for (i = 0; i < 8; ++i) {
            sprintf(temp, PlayerCharacter.text, i);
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
            sprintf(temp, NonPlayerCharacter.text, i);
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

    if (event == FEHashUpper(UndoChanges.text)) {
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
        engine->QueueMessage(FEHashUpper(MPBotParentClose.text), 0, package, (FEObject *)-3, 0);
    }
    if (changed) {
        SetOptionsProperties();
        g_Shell.PlayShellSound((EShellSoundType)10);
    }
    return 0;
}

#ifdef DECOMP_COMPARE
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
                            sprintf(temp, PlayerName.text, pad + 1);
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
    sprintf(temp, common.ColorFormat, number);
    SetScript(package, common.ButtonGroup, temp);
    sprintf(temp, common.PlayerButtonFormat, number);
    --number;
    FEObject *button = package->FindObjectByName(temp);
    package->SetCurrentButton(engine, button, false);
    SetScript(package, temp, common.NoFlash);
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
#endif
