// AI-assisted GR8E69 reconstruction. See docs/research/frontend-save-handlers.md.
#include "PackageHandlers.h"
#include "SaveGamePopups.h"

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

extern unsigned long save1Hash asm("SAVE_P1.3441");
extern int save1Guard asm("_.tmp_0.3442");
extern unsigned long save2Hash asm("SAVE_P2.3443");
extern int save2Guard asm("_.tmp_1.3444");

int HandlerPauseOutroCoop::HandleEvent(unsigned int event, FEObject *object, unsigned long param) {
    if (!save1Guard) {
        unsigned long id = FEHashUpper("Save Profile 1");
        save1Hash = id;
        save1Guard = 1;
    }
    if (!save2Guard) {
        unsigned long id = FEHashUpper("Save Profile 2");
        save2Hash = id;
        save2Guard = 1;
    }
    if (event == save1Hash || event == save2Hash) {
        int player = event == save1Hash ? 0 : 1;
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
