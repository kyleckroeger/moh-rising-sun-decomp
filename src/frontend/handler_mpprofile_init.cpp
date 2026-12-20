// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-handlers.md.
#include "PackageHandlers.h"
#include "MemoryCardDevice.h"
#include "GameSettings.h"
#include <stdlib.h>
#include "Shell.h"
#include <stdio.h>
#include <string.h>
extern int g_bAutoJumpToKeyboard;
void HandlerMPProfile::InKeyboard() { g_bAutoJumpToKeyboard = 0; }
void HandlerMPProfile::InSelection() { g_bAutoJumpToKeyboard = 1; }

HandlerMPProfile::HandlerMPProfile() {}
static inline void ClearBits(unsigned char &bits, unsigned char mask) { bits &= ~mask; }
int HandlerMPProfile::Init(const char *name) {
    unknown_54 = 0;
    g_Shell.RemoveMPViewPorts();
    ClearBits(shell->mpPlayerCount, package->controlMask);
    ClearBits(shell->unknown_18a2[0], package->controlMask);
    ClearBits(shell->unknown_18a2[1], package->controlMask);
    ClearBits(shell->unknown_18a2[2], package->controlMask);
    if (package->FindObjectByName("Quadrant Group")) {
        if (g_Shell.inMultiplayer) {
            unsigned long player = (unsigned long)package->controlMask >> 1;
            if (player == 4) {
                player = 3;
            }
            switch ((unsigned char)g_inputMgr.GetPortNum(player)) {
            case 0:
                if (g_Shell.inMultiplayer) {
                    SetScript(package, "Quadrant Group", "UpperLeft");
                } else {
                    SetScript(package, "Quadrant Group", "Top");
                }
                break;
            case 1:
                if (g_Shell.inMultiplayer) {
                    SetScript(package, "Quadrant Group", "UpperRight");
                } else {
                    SetScript(package, "Quadrant Group", "Bottom");
                }
                break;
            case 2:
                SetScript(package, "Quadrant Group", "LowerLeft");
                break;
            case 3:
                SetScript(package, "Quadrant Group", "LowerRight");
                break;
            }
        } else if (g_Shell.IsCoopOnTop(package->controlMask)) {
            SetScript(package, "Quadrant Group", "Top");
        } else {
            SetScript(package, "Quadrant Group", "Bottom");
        }
    }
    unknown_58 = 0;
    for (int i = 0; i < 2; i++) {
        char groupName[40];
        sprintf(groupName, "Profile Group %d", i);
        groupHashes[i] = FEHashUpper(groupName);
    }
    return PackageHandler::Init(name);
}

extern unsigned long tickChanged asm("uDEVICE_CHANGED.3399");
extern int tickChangedGuard asm("_.tmp_0.3400");
extern unsigned long uDEVICE_CHANGED asm("uDEVICE_CHANGED.3404");
extern int uDEVICE_CHANGEDGuard asm("_.tmp_1.3405");
extern unsigned long uSETUP_MENU asm("uSETUP_MENU.3406");
extern int uSETUP_MENUGuard asm("_.tmp_2.3407");
extern unsigned long uSCROLL_UP asm("uSCROLL_UP.3408");
extern int uSCROLL_UPGuard asm("_.tmp_3.3409");
extern unsigned long uSCROLL_DOWN asm("uSCROLL_DOWN.3410");
extern int uSCROLL_DOWNGuard asm("_.tmp_4.3411");
extern unsigned long uLOAD_PROFILE asm("uLOAD_PROFILE.3412");
extern int uLOAD_PROFILEGuard asm("_.tmp_5.3413");
extern unsigned long uNO_PROFILES asm("uNO_PROFILES.3414");
extern int uNO_PROFILESGuard asm("_.tmp_6.3415");
extern unsigned long uAPPEAR asm("uAPPEAR.3416");
extern int uAPPEARGuard asm("_.tmp_7.3417");
extern unsigned long uDISAPPEAR asm("uDISAPPEAR.3418");
extern int uDISAPPEARGuard asm("_.tmp_8.3419");
extern unsigned long uIDLE asm("uIDLE.3420");
extern int uIDLEGuard asm("_.tmp_9.3421");
extern unsigned long uHIDE asm("uHIDE.3422");
extern int uHIDEGuard asm("_.tmp_10.3423");
extern unsigned long uHIGHLIGHT asm("uHIGHLIGHT.3424");
extern int uHIGHLIGHTGuard asm("_.tmp_11.3425");
extern unsigned long uSHOW asm("uSHOW.3426");
extern int uSHOWGuard asm("_.tmp_12.3427");
extern unsigned long uLOADWAIT asm("uLOADWAIT.3428");
extern int uLOADWAITGuard asm("_.tmp_13.3429");
extern unsigned long uPROFILENAME asm("uPROFILENAME.3430");
extern int uPROFILENAMEGuard asm("_.tmp_14.3431");
extern unsigned long uMEMCARDNAME asm("uMEMCARDNAME.3432");
extern int uMEMCARDNAMEGuard asm("_.tmp_15.3433");

void HandlerMPProfile::HandleTick() {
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

// File-local storage for the shared card label and its once-only teardown.
extern FEWideString deviceName asm("deviceName.3437");
extern int deviceNameGuard asm("_.tmp_16.3438");
extern "C" void ConstructDeviceName(FEWideString *) asm("__12FEWideString");
static void DestroyDeviceName() asm("__tcf_0");
static void DestroyDeviceName() { deviceName.FEWideString::~FEWideString(); }

#ifdef DECOMP_COMPARE
int HandlerMPProfile::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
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
    if (!uLOADWAITGuard) {
        uLOADWAIT = FEHashUpper("Load Wait");
        uLOADWAITGuard = 1;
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
            m_lastProfile = 0;
            for (unsigned int i = 0; i < g_hMemoryCard->GetDeviceCount(); ++i) {
                if (g_hMemoryCard->GetDevice(i)->IsAvailable())
                    g_hMemoryCard->ScanVisibly(*this, i);
            }
        }
        if (!m_lastProfile && event == uSETUP_MENU && g_bAutoJumpToKeyboard)
            engine->QueueMessage(uNO_PROFILES, 0, package, (FEObject *)-3, 0);
        if (event == uDEVICE_CHANGED) {
            for (unsigned int i = 0; i < g_hMemoryCard->GetDeviceCount(); ++i) {
                if (g_hMemoryCard->GetDevice(i)->WasJustRemoved()) {
                    for (unsigned int j = 0; j < m_lastProfile; ++j) {
                        if (m_profiles[j].size == i) {
                            for (int k = j + 1; k < m_lastProfile; ++k)
                                m_profiles[k - 1] = m_profiles[k];
                            --j;
                            --m_lastProfile;
                            m_profiles[m_lastProfile].size = 0xbad;
                            m_profiles[m_lastProfile].name[0] = 0;
                        }
                    }
                }
            }
            for (unsigned int i = 0; i < g_hMemoryCard->GetDeviceCount(); ++i) {
                if (g_hMemoryCard->GetDevice(i)->WasJustInserted())
                    g_hMemoryCard->ScanVisibly(*this, i);
            }
            unknown_58 = 0;
            engine->QueueMessage(FEHashUpper("Force Child Profile Update"), 0, 0, (FEObject *)-2, 0);
        }
    } else if (event == uSCROLL_UP) {
        if (unknown_58 > 0) {
            g_Shell.PlayShellSound((EShellSoundType)10);
            --unknown_58;
        }
    } else if (event == uSCROLL_DOWN) {
        if (unknown_58 < m_lastProfile - 1) {
            g_Shell.PlayShellSound((EShellSoundType)10);
            ++unknown_58;
        }
    } else if (event == FEHashUpper("Game Load Selected Profile")) {
        int i = 0;
        for (; i < 2; ++i) {
            if (object->hash == groupHashes[i]) break;
        }
        if (unknown_58 == 0 && i == 0) {
            engine->QueueMessage(uNO_PROFILES, 0, package, (FEObject *)-3, 0);
        } else if (!unknown_54) {
            SProfileScanEntry entry = m_profiles[i + unknown_58 - 1];
            int slot = 0;
            int player = 0;
            unsigned char mask = g_Shell.coopJoinBits;
            if (g_Shell.inCoop) {
                player = !shell->IsCoopOnTop(package->controlMask);
            } else {
                for (int j = 0; j < 4; ++j) {
                    unsigned int bit = 1 << j;
                    if (mask & bit) {
                        if (package->controlMask & bit) {
                            player = slot;
                            break;
                        }
                        ++slot;
                    }
                }
            }
            SPlayerProfile *profile = g_GameSettings.GetProfile(player);
            g_GameSettings.CopyNameIntoSettings(entry.name, player);
            profile->device = entry.size;
            unknown_54 = 1;
            engine->QueueMessage(uLOADWAIT, 0, package, (FEObject *)-3, 0);
        }
    } else if (event == FEHashUpper("Force Child Profile Update")) {
        // Refresh the shared profile list below.
    } else {
        printf("Unknown event %x from package '%s'\n", event, package->name);
        return 0;
    }

    if (unknown_58 > m_lastProfile) unknown_58 = 0;
    unsigned long highlight = uHIGHLIGHT;
    for (int i = 1; i >= 0; --i) {
        int firstIndex = unknown_58 - 1;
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
        } else if (index < m_lastProfile) {
            EnableButton(package, groupName);
            SProfileScanEntry &entry = m_profiles[index];
            FEObject *button = package->FindObjectByName(groupName);
            if (button) {
                if (button->currentScript->hash == highlight)
                    SetScript(package, groupName, "Highlight");
                else
                    SetScript(package, groupName, "Idle");
            }
            if (!deviceNameGuard) {
                ConstructDeviceName(&deviceName);
                deviceNameGuard = 1;
                atexit(DestroyDeviceName);
            }
            deviceName = (const short *)g_hMemoryCard->GetDevice(entry.size)->GetName();
            SetGroupString(groupHashes[i], uPROFILENAME, entry.name);
            SetGroupString(groupHashes[i], uMEMCARDNAME, &deviceName);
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
    if (unknown_58 > 0) SetScript(package, "Up arrow", "Show");
    else SetScript(package, "Up arrow", "Hide");
    if (unknown_58 < m_lastProfile - 1) SetScript(package, "Down arrow", "Show");
    else SetScript(package, "Down arrow", "Hide");
    return 0;
}
#endif
