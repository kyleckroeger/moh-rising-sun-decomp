// shellManagerScreens.cpp: the second part of shellManager.cpp, which says why the file is split. It has ShellManager's
// localization, screens and sounds, multiplayer and co-op joining, and CShellMovieSettings, the movie paths from game.cfg.
// AI-assisted GR8E69 reconstruction. See docs/Frontend.md, docs/research/frontend-mp-options.md and
// docs/research/frontend-screens.md.
#include "profile.h"
#include <map>
#include "FEString.h"
#include "FEGroup.h"
#include "FELocalizer.h"
#include "GameSettings.h"
#include "GameSettingsViews.h"
#include "GameLoop.h"
#include "Shell.h"
#include "ShellManager.h"
#include <string.h>
#include <stdio.h>
#include "SoundAliasEvent.h"
#include "SoundEventInit.h"
#include "StringCRC.h"

extern CInputManager g_inputMgr;
void DebugMsg(const char *, ...);
extern "C" int strcasecmp(const char *, const char *);

int ShellManager::LocalizeObjects(FEObject *object) {
    char buffer[256];
    memset(buffer, 0, sizeof(buffer));
    if (!engine) {
        printf("ShellManager::LocalizePackage: No Feng Engine passed, so returning without doing anything.\n");
        return 0;
    }
    while (object) {
        if (object->type == 5) {
            LocalizeObjects((FEObject *)((FEGroup *)object)->childList.head);
        } else if (object->type == 2) {
            FEString *field = (FEString *)object;
            if (!field) {
                printf("Error: Could not convert FEng string %s.\n", object->name);
                object = (FEObject *)object->next;
                continue;
            }
            char *label = field->label;
            if (!label) {
                char warning[256];
                memset(warning, 0, sizeof(warning));
                sprintf(warning, "FEString %s has no label.\n", field->name);
            }
            FEWideString *text = localizer->GetString(label, 0);
            if (!text) {
                char original[1024];
                memset(original, 0, sizeof(original));
                field->text.Convert(original);
                if (strlen(label) > 1)
                    printf("\n####### WARNING: No entry in localize.txt for >%s<.\n####### Original Text was >%s<\n", label, original);
            } else {
                field->text = text->text;
                field->flags |= 0x00400000;
            }
        }
        object = (FEObject *)object->next;
    }
    return 0;
}

void TLT_ForceLoadFileNormalLocked(bool);
void *TLT_LoadFileNormal(const char *, int *, int);
void TLT_CloseFile(void *);

int ShellManager::InitLocalizer(const char *file, const char *language) {
    if (!file || !language)
        return -1;
    if (localizer->numStrings)
        return -1;
    char path[512], message[512];
    sprintf(path, "Global%s%s%s%s", "@", language, "@", file);
    int size = 0;
    TLT_ForceLoadFileNormalLocked(true);
    void *data = TLT_LoadFileNormal(path, &size, 0);
    TLT_ForceLoadFileNormalLocked(false);
    if (!data) {
        sprintf(message, "ERROR: Failed to load string location file %s\n", path);
        return -1;
    }
    if (!localizer->ReadLocaleData(data, size)) {
        sprintf(message, "ERROR: Failed to load string location file %s\n", path);
        TLT_CloseFile(data);
        return -1;
    }
    TLT_CloseFile(data);
    return 0;
}

void ShellManager::DebugMessageQueued(unsigned long message, FEObject *from, FEPackage *, FEObject *to, unsigned long mask) {
    DebugMsg("FEng Queued msg %X, from %X to %X, mask is %X\n", message, from, to, mask);
}
void ShellManager::DebugMessageProcessed(unsigned long message, FEObject *from, FEObject *to, FEPackage *, unsigned long mask) {
    DebugMsg("FEng Processed msg %X, from %X to %X, mask is %X\n", message, to, from, mask);
}

void ShellManager::Reset(const char *screen) {
    int popped = 0;
    FEPackage *package = (FEPackage *)engine->packages.head;
    if (package) {
        popped = 1;
        for (; package; package = (FEPackage *)package->next) engine->QueuePackagePop(package);
    }
    if (popped) Process(20);
    if (screen) engine->QueuePackagePush(screen, 0, 255);
    engine->resetRequested = 1;
}

int ShellManager::HasScreen(const char *name) {
    int found = 0;
    FEPackage *next;
    for (FEPackage *p = (FEPackage *)engine->packages.head; p; p = next) {
        next = (FEPackage *)p->next;
        if (strcasecmp(p->fileName, name) == 0) {
            found = 1;
            break;
        }
    }
    return found;
}
void ShellManager::InitMovies() {
    CShellMovieSettings *settings = &movies;
    if (!settings->loaded) {
        CConfigFile config("data\\game.cfg");
        settings->Load(config);
    }
}

inline SoundAliasEvent::~SoundAliasEvent() {}
static inline void SetAlias(SoundAliasEvent &event, const char *name) { event.alias = GetStringCRC(name); }

void ShellManager::PlayShellSound(EShellSoundType type) {
    SoundAliasEvent sound;
    if (g_GameFlow.levelIsShell) {
        switch ((int)type) {
        case 0: SetAlias(sound, "ToggleOff"); break;
        case 1: SetAlias(sound, "ToggleOn"); break;
        case 2: SetAlias(sound, "ProjectorOn"); break;
        case 3: SetAlias(sound, "ProjectorScreenUp"); break;
        case 4: SetAlias(sound, "CodeAccept"); break;
        case 5: SetAlias(sound, "CodeReject"); break;
        case 6: SetAlias(sound, "SliderUp"); break;
        case 7: SetAlias(sound, "SliderDown"); break;
        case 8: SetAlias(sound, "PaperPU"); break;
        case 9: SetAlias(sound, "DrumBack"); break;
        case 10: SetAlias(sound, "DrumMvmt"); break;
        case 11: SetAlias(sound, "DrumSelect"); break;
        case 14: SetAlias(sound, "TypeKey"); break;
        case 15: SetAlias(sound, "TypeKeyBack"); break;
        case 16: SetAlias(sound, "TypeKeyEnd"); break;
        default: return;
        }
    } else {
        switch ((int)type) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 10:
        case 15:
            SetAlias(sound, "MenuSelect");
            break;
        case 9:
        case 11:
        case 14:
        case 16:
            SetAlias(sound, "Pause");
            break;
        default:
            return;
        }
    }
    sound.SendEvent();
}

void ShellManager::Push(const char *name) {
    if (name) engine->QueuePackagePush(name, 0, 255);
}
void ShellManager::Swap(const char *name, FEPackage *package) { engine->QueuePackageSwitch(name, package); }

void ShellManager::DoPackageControlMaskUpdating() {
    FEList *list = &engine->packages;
    if (list) {
        const char *splitName = "4WaySplit.fng";
        if (list->FindNode(splitName) || list->FindNode("Coop4WaySplit.fng")) {
            static const unsigned long szMPJoinNameHash = FEHashUpper("MPJoin.fng");
            static const unsigned long szMPWaitingNameHash = FEHashUpper("MPWaitingJoin.fng");
            static const unsigned long szMPFourWaySplitNameHash = FEHashUpper(splitName);
            static const unsigned long szMPCoopFourWaySplitNameHash = FEHashUpper("Coop4WaySplit.fng");
            unsigned char ports = 15;
            coopJoinBits &= ~ports;
            for (FEPackage *p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
                if (p->hash == szMPJoinNameHash || p->hash == szMPWaitingNameHash) {
                    int device = g_inputMgr.FindDeviceIDFromPortNum(p->groupId);
                    if (device != -1) {
                        int mask = 1 << device;
                        p->controlMask = mask;
                        if (p->hash == szMPWaitingNameHash) coopJoinBits |= mask;
                    }
                }
                if (p->hash == szMPFourWaySplitNameHash || p->hash == szMPCoopFourWaySplitNameHash) {
                    p->controlMask = 255;
                    p->groupId = -1;
                }
            }
        }
    }
}

void ShellManager::DoCoopPackageControlMaskUpdating() {
    if (GetNumCoopPlayers() != 1) return;
    FEList *list = &engine->packages;
    if (list) {
        static unsigned int szMPJoinNameHash = FEHashUpper("MPJoin.fng");
        static unsigned int szMPWaitingJoinNameHash = FEHashUpper("MPWaitingJoin.fng");
        FEPackage *waiting = 0;
        FEPackage *p;
        for (p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
            if (p->hash != szMPWaitingJoinNameHash) continue;
            waiting = p;
            break;
        }
        if (waiting) {
            unsigned int joinHash = szMPJoinNameHash;
            for (p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
                if (p->hash == joinHash) {
                    p->controlMask = ~(unsigned char)waiting->controlMask & 15;
                    break;
                }
            }
        }
    }
}

// Both player slots go through one setter: the unchanged one is read and written back. Name inferred.
static inline void SetProfileIndices(signed char first, signed char second) {
    g_GameSettings.profile->profileIndex[0] = first;
    g_GameSettings.profile->profileIndex[1] = second;
}

void ShellManager::DoCoopJoinInfoUpdating() {
    for (int i = 0; i < 2; ++i) {
        if (coopJoin[i].port != -1) {
            unsigned char device = g_inputMgr.FindDeviceIDFromPortNum(coopJoin[i].port);
            coopJoin[i].mask = 1 << device;
            if (i == 0) {
                SetProfileIndices(device, g_GameSettings.profile->profileIndex[1]);
            } else if (i == 1) SetProfileIndices(g_GameSettings.profile->profileIndex[0], device);
        }
    }
}

void ShellManager::DoMPJoinScreenUpdate() {
    if (!inMultiplayer || unknown_3bc8)
        return;
    FEPackageList *list = (FEPackageList *)&engine->packages;
    if (!list)
        return;
    FEPackage *split = (FEPackage *)((FEList *)list)->FindNode("4WaySplit.fng");
    if (!split)
        return;
    int ports = (unsigned char)g_inputMgr.GetNumPorts();
    for (int i = 0; i < ports; ++i) {
        if (g_inputMgr.IsActive(i)) {
            if (!list->FindPackage(i)) {
                int device = g_inputMgr.FindDeviceIDFromPortNum(i);
                engine->QueuePackagePush("MPJoin.fng", split, 1 << device);
                ++joinScreens;
            }
        } else {
            FEPackage *package = list->FindPackage(i);
            if (package) {
                engine->QueuePackagePop(package);
                --joinScreens;
            }
        }
    }
}

void ShellManager::DoMPControllerChecks() {}
void ShellManager::RemoveMPViewPorts() {
    if (engine) {
        FEPackageList *list = (FEPackageList *)&engine->packages;
        if (list) {
            unsigned long viewport = FEHashUpper("MPJoin.fng");
            unsigned long split = FEHashUpper("MPWaitingJoin.fng");
            for (int i = 0; i < (unsigned char)g_inputMgr.GetNumPorts(); i++) {
                FEPackage *p = list->FindPackage((unsigned char)i);
                if (p && (p->hash == viewport || p->hash == split)) engine->QueuePackagePop(p);
            }
        }
    }
}
void ShellManager::ResetActiveControllerIndicies() {
    for (int i = 0; i < 4; i++) activeControllers[i] = -1;
}
void ShellManager::SetActiveControllerIndicies() {
    ResetActiveControllerIndicies();
    FEPackageList *list = (FEPackageList *)&engine->packages;
    if (list) {
        signed char count = 0;
        for (int i = 0; i <= 3; i++) {
            if ((coopJoinBits >> i) & 1) {
                FEPackage *package = list->FindPackage("MPWaitingJoin.fng", i);
                if (package) activeControllers[count++] = package->groupId;
            }
        }
    }
}

// Accessor inferred from the code around the loop; its name is not in the symbols.
static inline signed char GroupId(const FEPackage *package) { return package->groupId; }

void ShellManager::DoCoopJoinScreenUpdate() {
    if (!inCoop || unknown_3bc8)
        return;
    FEList *list = &engine->packages;
    if (!list || !list->FindNode("Coop4WaySplit.fng"))
        return;
    for (int i = 0; i < 2; ++i) {
        if (!coopJoin[i].package || coopJoin[i].port == -1 || g_inputMgr.IsActive(coopJoin[i].port))
            continue;
        static const unsigned long szMPWaitingNameHash = FEHashUpper("MPWaitingJoin.fng");
        for (FEPackage *p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
            if (p->hash == szMPWaitingNameHash && GroupId(p) == coopJoin[i].port) {
                DoCoopUnjoin(p, GroupId(p));
                engine->QueueMessage(FEHashUpper("Feng Player Unjoin"), 0, p, (FEObject *)-3, 0);
            }
        }
    }
}

void ShellManager::DoCoopControllerChecks() {}
void ShellManager::ResetCoopJoinInfo(signed char index) {
    if (index == -1) {
        for (unsigned char i = 0; i <= 1; i++) {
            coopJoin[i].package = 0;
            coopJoin[i].port = -1;
            coopJoin[i].mask = 0;
        }
    } else {
        coopJoin[index].package = 0;
        coopJoin[index].port = -1;
        coopJoin[index].mask = 0;
    }
}

void ShellManager::ResetCoopJoinInfoFromPortNum(unsigned char port) {
    for (unsigned char i = 0; i < 2; ++i) {
        if (coopJoin[i].port == port) {
            coopJoin[i].package = 0;
            coopJoin[i].port = -1;
            coopJoin[i].mask = 0;
            break;
        }
    }
}
void ShellManager::SetCoopJoinInfo(FEPackage *package, unsigned long mask) {
    int i;
    for (i = 0; i < 2; ++i) {
        if (!coopJoin[i].package) break;
    }
    coopJoin[i].package = package;
    unsigned char device = GetDeviceIndexFromControlMask(package->controlMask);
    coopJoin[i].port = g_inputMgr.GetPortNum(device);
    if (i == 0) {
        SetProfileIndices(device, g_GameSettings.profile->profileIndex[1]);
    } else if (i == 1) SetProfileIndices(g_GameSettings.profile->profileIndex[0], device);
    coopJoin[i].mask = mask;
}

int ShellManager::IsCoopOnTop(unsigned char mask) {
    unsigned char port = GetPortNumFromControlMask(mask);
    return coopJoin[0].port == port;
}
int ShellManager::IsCoopOnTopFromPortNum(unsigned char port) { return coopJoin[0].port == port; }

// The two helpers below are inferred: a package's group setter and the ports a control mask leaves free.
static inline void SetGroupId(FEPackage *package, signed char group) { package->groupId = group; }
static inline unsigned char OtherPorts(unsigned char mask) { return ~mask & 15; }
// Inferred inline setter; the index is a parameter.
static inline void SetQuadrantUsed(ShellManager *shell, int quadrant, int used) { shell->quadrantUsed[quadrant] = used; }

void ShellManager::DoCoopUnjoin(FEPackage *current, signed char controller) {
    unsigned long mask = current->controlMask;
    unsigned char port;
    if (controller == -1)
        port = GetPortNumFromControlMask(mask);
    else
        port = controller;
    bool top;
    if (IsCoopOnTopFromPortNum(port)) {
        SetQuadrantUsed(this, 0, 0);
        top = true;
    } else {
        quadrantUsed[1] = 0;
        top = false;
    }
    ResetCoopJoinInfoFromPortNum(port);
    unsigned char unjoining = mask;
    coopJoinBits &= ~unjoining;
    int players = GetNumCoopPlayers();
    if (players == 1) {
        FEList *list = &engine->packages;
        if (list) {
            unsigned long hash = FEHashUpper("MPWaitingJoin.fng");
            for (FEPackage *other = (FEPackage *)list->head; other; other = (FEPackage *)other->next) {
                if (other->hash == hash && other != current) {
                    current->controlMask = OtherPorts(other->controlMask);
                    SetGroupId(current, -1);
                    break;
                }
            }
        }
    } else if (players == 0) {
        FEList *list = &engine->packages;
        if (!list)
            return;
        unsigned long hash = FEHashUpper("MPJoin.fng");
        FEPackage *other = (FEPackage *)list->head;
        while (other && (other->hash != hash || other == current))
            other = (FEPackage *)other->next;
        if (!other) {
            hash = FEHashUpper("MPWaitingJoin.fng");
            other = (FEPackage *)list->head;
            while (other && (other->hash != hash || other == current))
                other = (FEPackage *)other->next;
        }
        if (other) {
            if (top) {
                current->controlMask = 0xaf;
                current->groupId = -1;
                other->controlMask = 0xb0;
                other->groupId = -1;
            } else {
                current->controlMask = 0xb0;
                current->groupId = -1;
                other->controlMask = 0xaf;
                other->groupId = -1;
            }
        }
    }
}

signed char ShellManager::GetDeviceIndexFromControlMask(unsigned long mask) {
    signed char index = mask >> 1;
    if (index == 4) index = 3;
    return index;
}
signed char ShellManager::GetPortNumFromControlMask(unsigned long mask) {
    return g_inputMgr.GetPortNum(GetDeviceIndexFromControlMask(mask));
}
void ShellManager::SetKeyboardString(const char *text) { strncpy(keyboardString, text, 17); }

void ShellManager::SetStartMPDataFromShell() {
    MPSetup()->flags &= ~0x40000000;
    MPSetup()->flags |= 0x08000000;
    g_GameSettings.profile->unknown_3201c[2] = 5;
    g_GameSettings.profile->unknown_3201c[0] = 2;
    g_GameFlow.startingMP = 1;
    if (mpPlayerCount) g_GameSettings.profile->unknown_321e5 = mpPlayerCount;
}

unsigned char ShellManager::GetNumCoopPlayers() {
    unsigned char count = 0;
    for (unsigned char i = 0; i <= 3; i++) count += (coopJoinBits >> i) & 1;
    return count;
}

signed char ShellManager::GetIndexPadLastPressedAccept() {
    return engine ? engine->lastAcceptPad : -1;
}

CShellMovieSettings::CShellMovieSettings() { Reset(); }
CShellMovieSettings::~CShellMovieSettings() {}
void CShellMovieSettings::Reset() {
    fontName[0] = 0;
    backName[0] = 0;
    for (int i = 0; i < 11; i++) {
        paths[0][i].movie[0] = 0;
        paths[0][i].text[0] = 0;
        paths[0][i].time[0] = 0;
        paths[1][i].movie[0] = 0;
        paths[1][i].text[0] = 0;
        paths[1][i].time[0] = 0;
        paths[2][i].movie[0] = 0;
        paths[2][i].text[0] = 0;
        paths[2][i].time[0] = 0;
        paths[3][i].movie[0] = 0;
        paths[3][i].text[0] = 0;
        paths[3][i].time[0] = 0;
    }
    demo.movie[0] = 0;
    demo.text[0] = 0;
    demo.time[0] = 0;
    loaded = 0;
}
void CShellMovieSettings::Load(CConfigFile &config) {
    char name[64];
    sprintf(name, "%s", "game");
    if (config.SetSection(name)) {
        config.AsString("movie_font", fontName, 64);
        config.AsString("movie_back", backName, 64);
        config.AsString("credits_movie", credits.movie, 64);
        config.AsString("credits_text", credits.text, 64);
        config.AsString("credits_time", credits.time, 64);
    }
    for (int i = 0; i <= 10; i++) LoadSection(config, i);
    loaded = 1;
}
void CShellMovieSettings::LoadSection(CConfigFile &config, int index) {
    char name[64];
    sprintf(name, "1_%d", index + 1);
    if (config.SetSection(name)) {
        {
            _ShellMoviePaths *p = &paths[0][index];
            config.AsString("historical_movie", p->movie, 64);
            config.AsString("historical_text", p->text, 64);
            config.AsString("historical_time", p->time, 64);
        }
        {
            _ShellMoviePaths *p = &paths[1][index];
            config.AsString("veteran_movie", p->movie, 64);
            config.AsString("veteran_text", p->text, 64);
            config.AsString("veteran_time", p->time, 64);
        }
        {
            _ShellMoviePaths *p = &paths[2][index];
            config.AsString("anim_movie", p->movie, 64);
            config.AsString("anim_text", p->text, 64);
            config.AsString("anim_time", p->time, 64);
        }
        {
            _ShellMoviePaths *p = &paths[3][index];
            config.AsString("letter_movie", p->movie, 64);
            config.AsString("letter_text", p->text, 64);
            config.AsString("letter_time", p->time, 64);
        }
    }
    sprintf(name, "1_16");
    if (config.SetSection(name)) {
        config.AsString("demo_movie", demo.movie, 64);
        config.AsString("demo_text", demo.text, 64);
        config.AsString("demo_time", demo.time, 64);
    }
}
_ShellMoviePaths *CShellMovieSettings::GetMoviePathsStruct(EMovieType type, int index) { int slot = index - 1;
    return &paths[type][slot]; }
