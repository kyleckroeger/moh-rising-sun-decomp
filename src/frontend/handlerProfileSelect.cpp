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

extern int g_bAutoJumpToKeyboard;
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

extern unsigned long tickChanged asm("uDEVICE_CHANGED.3354");
extern int tickChangedGuard asm("_.tmp_0.3355");
extern unsigned long uDEVICE_CHANGED asm("uDEVICE_CHANGED.3359");
extern int uDEVICE_CHANGEDGuard asm("_.tmp_1.3360");
extern unsigned long uSETUP_MENU asm("uSETUP_MENU.3361");
extern int uSETUP_MENUGuard asm("_.tmp_2.3362");
extern unsigned long uSCROLL_UP asm("uSCROLL_UP.3363");
extern int uSCROLL_UPGuard asm("_.tmp_3.3364");
extern unsigned long uSCROLL_DOWN asm("uSCROLL_DOWN.3365");
extern int uSCROLL_DOWNGuard asm("_.tmp_4.3366");
extern unsigned long uLOAD_PROFILE asm("uLOAD_PROFILE.3367");
extern int uLOAD_PROFILEGuard asm("_.tmp_5.3368");
extern unsigned long uNO_PROFILES asm("uNO_PROFILES.3369");
extern int uNO_PROFILESGuard asm("_.tmp_6.3370");
extern unsigned long uAPPEAR asm("uAPPEAR.3371");
extern int uAPPEARGuard asm("_.tmp_7.3372");
extern unsigned long uDISAPPEAR asm("uDISAPPEAR.3373");
extern int uDISAPPEARGuard asm("_.tmp_8.3374");
extern unsigned long uIDLE asm("uIDLE.3375");
extern int uIDLEGuard asm("_.tmp_9.3376");
extern unsigned long uHIDE asm("uHIDE.3377");
extern int uHIDEGuard asm("_.tmp_10.3378");
extern unsigned long uHIGHLIGHT asm("uHIGHLIGHT.3379");
extern int uHIGHLIGHTGuard asm("_.tmp_11.3380");
extern unsigned long uSHOW asm("uSHOW.3381");
extern int uSHOWGuard asm("_.tmp_12.3382");
extern unsigned long uPROFILENAME asm("uPROFILENAME.3383");
extern int uPROFILENAMEGuard asm("_.tmp_13.3384");
extern unsigned long uMEMCARDNAME asm("uMEMCARDNAME.3385");
extern int uMEMCARDNAMEGuard asm("_.tmp_14.3386");
extern unsigned long uPROFILES_FOUND asm("uPROFILES_FOUND.3387");
extern int uPROFILES_FOUNDGuard asm("_.tmp_15.3388");

void HandlerProfileSelect::HandleTick() {
    InSelection();
    CMemoryCard::Device::Update(false);
    if (CMemoryCard::Device::ChangeOfState()) {
        if (!tickChangedGuard) {
            unsigned long id = FEHashUpper("Device Changed");
            tickChanged = id;
            tickChangedGuard = 1;
        }
        QueueMessage(tickChanged);
    }
}

int HandlerProfileSelect::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    if (!uDEVICE_CHANGEDGuard) {
        unsigned long id = FEHashUpper("Device Changed");
        uDEVICE_CHANGED = id;
        uDEVICE_CHANGEDGuard = 1;
    }
    if (!uSETUP_MENUGuard) {
        unsigned long id = FEHashUpper("Setup Menu");
        uSETUP_MENU = id;
        uSETUP_MENUGuard = 1;
    }
    if (!uSCROLL_UPGuard) {
        uSCROLL_UP = FEHashUpper("Game Scroll Up");
        uSCROLL_UPGuard = 1;
    }
    if (!uSCROLL_DOWNGuard) {
        uSCROLL_DOWN = FEHashUpper("Game Scroll Down");
        uSCROLL_DOWNGuard = 1;
    }
    if (!uLOAD_PROFILEGuard) {
        uLOAD_PROFILE = FEHashUpper("Game Load Selected Profile");
        uLOAD_PROFILEGuard = 1;
    }
    if (!uNO_PROFILESGuard) {
        uNO_PROFILES = FEHashUpper("Game No Profiles");
        uNO_PROFILESGuard = 1;
    }
    if (!uAPPEARGuard) {
        uAPPEAR = FEHashUpper("Appear");
        uAPPEARGuard = 1;
    }
    if (!uDISAPPEARGuard) {
        uDISAPPEAR = FEHashUpper("Disappear");
        uDISAPPEARGuard = 1;
    }
    if (!uIDLEGuard) {
        uIDLE = FEHashUpper("Idle");
        uIDLEGuard = 1;
    }
    if (!uHIDEGuard) {
        uHIDE = FEHashUpper("Hide");
        uHIDEGuard = 1;
    }
    if (!uHIGHLIGHTGuard) {
        uHIGHLIGHT = FEHashUpper("Highlight");
        uHIGHLIGHTGuard = 1;
    }
    if (!uSHOWGuard) {
        uSHOW = FEHashUpper("Show");
        uSHOWGuard = 1;
    }
    if (!uPROFILENAMEGuard) {
        uPROFILENAME = FEHashUpper("Profile Name");
        uPROFILENAMEGuard = 1;
    }
    if (!uMEMCARDNAMEGuard) {
        uMEMCARDNAME = FEHashUpper("Memcard Name");
        uMEMCARDNAMEGuard = 1;
    }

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
            if (!uPROFILES_FOUNDGuard) {
                unsigned long id = FEHashUpper("Profiles Found");
                uPROFILES_FOUND = id;
                uPROFILES_FOUNDGuard = 1;
            }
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
