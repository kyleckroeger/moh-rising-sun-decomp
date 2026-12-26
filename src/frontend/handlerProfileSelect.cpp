// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-handlers.md.
// HandlerProfileSelect's card scan callback; see docs/Frontend.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "PackageHandlers.h"
#include "MemoryCardDevice.h"
#include "GameSettings.h"
#include <stdio.h>
#include <string.h>

static int g_bAutoJumpToKeyboard = 1;
void HandlerProfileSelect::InKeyboard() { g_bAutoJumpToKeyboard = 0; }
void HandlerProfileSelect::InSelection() { g_bAutoJumpToKeyboard = 1; }

HandlerProfileSelect::HandlerProfileSelect() {
    unknown_58 = 0;
    profileCount = 0;
    for (int i = 0; i < 6; i++) {
        char groupName[40];
        sprintf(groupName, "Profile Group %d", i);
        groupHashes[i] = FEHashUpper(groupName);
    }
    g_hMemoryCard->OnEnterInteractiveMode();
}


void HandlerProfileSelect::HandleTick() {
    InSelection();
    CMemoryCard::Device::Update(false);
    if (CMemoryCard::Device::ChangeOfState()) {
        static unsigned long uDEVICE_CHANGED = FEHashUpper("Device Changed");
        QueueMessage(uDEVICE_CHANGED);
    }
}

int HandlerProfileSelect::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    static unsigned long uDEVICE_CHANGED = FEHashUpper("Device Changed");
    static unsigned long uSETUP_MENU = FEHashUpper("Setup Menu");
    static unsigned long uSCROLL_UP = FEHashUpper("Game Scroll Up");
    static unsigned long uSCROLL_DOWN = FEHashUpper("Game Scroll Down");
    static unsigned long uLOAD_PROFILE = FEHashUpper("Game Load Selected Profile");
    static unsigned long uNO_PROFILES = FEHashUpper("Game No Profiles");
    static unsigned long uAPPEAR = FEHashUpper("Appear");
    static unsigned long uDISAPPEAR = FEHashUpper("Disappear");
    static unsigned long uIDLE = FEHashUpper("Idle");
    static unsigned long uHIDE = FEHashUpper("Hide");
    static unsigned long uHIGHLIGHT = FEHashUpper("Highlight");
    static unsigned long uSHOW = FEHashUpper("Show");
    static unsigned long uPROFILENAME = FEHashUpper("Profile Name");
    static unsigned long uMEMCARDNAME = FEHashUpper("Memcard Name");

    if (event == uDEVICE_CHANGED || event == uSETUP_MENU) {
        unknown_58 = 4;
        if (event == uSETUP_MENU) {
            CMemoryCard::Device::Update(true);
            profileCount = 0;
            for (unsigned int i = 0; i < g_hMemoryCard->GetDeviceCount(); ++i) {
                if (g_hMemoryCard->GetDevice(i)->IsAvailable())
                    g_hMemoryCard->ScanVisibly(*this, i);
            }
        }
        if (!profileCount && event == uSETUP_MENU && g_bAutoJumpToKeyboard)
            engine->QueueMessage(uNO_PROFILES, 0, package, (FEObject *)-3, 0);
        if (profileCount > 0 && event == uSETUP_MENU) {
            static unsigned long uPROFILES_FOUND = FEHashUpper("Profiles Found");
            QueueMessage(uPROFILES_FOUND);
        }
        if (event == uDEVICE_CHANGED) {
            for (unsigned int i = 0; i < g_hMemoryCard->GetDeviceCount(); ++i) {
                if (g_hMemoryCard->GetDevice(i)->WasJustRemoved()) {
                    for (unsigned int j = 0; j < profileCount; ++j) {
                        if (profiles[j].size == i) {
                            for (int k = j + 1; k < profileCount; ++k)
                                profiles[k - 1] = profiles[k];
                            --j;
                            --profileCount;
                            profiles[profileCount].size = 0xbad;
                            profiles[profileCount].name[0] = 0;
                        }
                    }
                }
            }
            for (unsigned int i = 0; i < g_hMemoryCard->GetDeviceCount(); ++i) {
                if (g_hMemoryCard->GetDevice(i)->WasJustInserted())
                    g_hMemoryCard->ScanVisibly(*this, i);
            }
            unknown_58 = 4;
        }
    } else if (event == uSCROLL_UP) {
        if (unknown_58 > 4) {
            g_Shell.PlayShellSound((EShellSoundType)10);
            --unknown_58;
        }
    } else if (event == uSCROLL_DOWN) {
        if (unknown_58 < profileCount - 1) {
            g_Shell.PlayShellSound((EShellSoundType)10);
            ++unknown_58;
        }
    } else if (event == uLOAD_PROFILE) {
        int i = 0;
        for (; i < 6; ++i) {
            if (object->hash == groupHashes[i]) break;
        }
        if (unknown_58 == 4 && i == 0) {
            engine->QueueMessage(uNO_PROFILES, 0, package, (FEObject *)-3, 0);
        } else {
            char mode = g_GameSettings.GetProfile(0)->soundMode;
            SProfileScanEntry &entry = profiles[unknown_58 + (i - 5)];
            if (g_hMemoryCard->Load(entry.name, entry.size, *g_GameSettings.GetProfile(0))) {
                bool changeMode = mode != g_GameSettings.GetProfile(0)->soundMode;
                g_GameSettings.GetProfile(0)->device = entry.size;
                g_Shell.savedProfilesCRC = g_GameSettings.GetProfilesCRCValue();
                g_GameSettings.InitControllerFromOptions(0);
                g_GameSettings.InitAudioFromOptions(0, changeMode);
                g_GameSettings.InitHUDFromOptions(0);
                g_cheats.invincible = false;
                g_cheats.infiniteAmmo = false;
                g_cheats.unknown_8 = false;
                g_cheats.unknown_c = false;
                g_cheats.unknown_10 = 0.0f;
                g_cheats.unknown_14 = false;
                g_cheats.unknown_18 = false;
                g_cheats.keepGrenadeSpeed = false;
                g_cheats.headShotsOnly = false;
                g_cheats.oneHitKills = false;
                g_cheats.oneShotKillsEnemies = false;
                g_cheats.unknown_2c = false;
                g_cheats.hugeArms = false;
                g_cheats.allReplayItems = false;
                int online = g_Shell.unknown_18c0;
                if (!online && !g_Shell.inCoop && !g_Shell.inMultiplayer)
                    g_GameSettings.InitCheatsFromOptions();
                if (g_Shell.unknown_18c0)
                    engine->QueuePackageSwitch("OnlineLauncher.fng", package);
                else
                    engine->QueueMessage(FEHashUpper("Game Load Successful"), 0, package, (FEObject *)-3, 0);
            } else {
                engine->QueueMessage(FEHashUpper("Game Load Failed"), 0, package, (FEObject *)-3, 0);
            }
        }
    } else {
        printf("Unknown event %x from package '%s'\n", event, package->name);
        return 0;
    }

    unsigned long highlight = uHIGHLIGHT;
    for (int i = 5; i >= 0; --i) {
        int firstIndex = unknown_58 - 5;
        int index = firstIndex + i;
        char groupName[40];
        sprintf(groupName, "Profile Group %d", i);
        if (index < 0) {
            const char *name = "NEW_PROFILE";
            int lang = GetCurrentLanguage();
            FEWideString *text = g_Shell.localizer->GetString(name, lang);
            if (text) {
                SetGroupString(groupHashes[i], uPROFILENAME, text);
                SetGroupString(groupHashes[i], uMEMCARDNAME, " ");
            }
            EnableButton(package, groupName);
            FEObject *button = package->FindObjectByName(groupName);
            if (button) {
                if (button->currentScript->hash == highlight)
                    SetScript(package, groupName, "Highlight");
                else
                    SetScript(package, groupName, "Idle");
            }
        } else if (index < profileCount) {
            EnableButton(package, groupName);
            SProfileScanEntry &entry = profiles[index];
            FEObject *button = package->FindObjectByName(groupName);
            if (button) {
                if (button->currentScript->hash == highlight)
                    SetScript(package, groupName, "Highlight");
                else
                    SetScript(package, groupName, "Idle");
            }
            if (entry.size != 0xbad) {
                FEWideString deviceName((const short *)g_hMemoryCard->GetDevice(entry.size)->GetName());
                SetGroupString(groupHashes[i], uPROFILENAME, entry.name);
                SetGroupString(groupHashes[i], uMEMCARDNAME, &deviceName);
            } else {
                SetGroupString(groupHashes[i], uPROFILENAME, " ");
                SetGroupString(groupHashes[i], uMEMCARDNAME, " ");
            }
        } else {
            DisableButton(package, groupName);
            FEObject *button = package->FindObjectByName(groupName);
            if (button && button->currentScript->hash == highlight) {
                FEObject *first = package->FindObjectByName("Profile Group 0");
                if (first) {
                    SetScript(package, "Profile Group 0", "Highlight");
                    package->SetCurrentButton(engine, first, false);
                }
            }
            SetScript(package, groupName, "Hide");
        }
    }
    if (unknown_58 > 4) SetScript(package, "Up arrow", "Show");
    else SetScript(package, "Up arrow", "Hide");
    if (unknown_58 < profileCount - 1) SetScript(package, "Down arrow", "Show");
    else SetScript(package, "Down arrow", "Hide");
    return 0;
}

void HandlerProfileSelect::Execute(const char *name, unsigned int size) {
    if (profileCount < 256) {
        SProfileScanEntry *entry = &profiles[profileCount];
        strncpy(entry->name, name, 8);
        entry->size = size;
        entry->name[8] = 0;
        profileCount++;
    }
}
