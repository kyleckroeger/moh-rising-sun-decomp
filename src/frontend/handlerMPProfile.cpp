// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-handlers.md.
// HandlerMPProfile's card scan callback and destructor; see docs/Frontend.md.
#include "FEString.h"
#include "FEGroup.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "MemoryCardDevice.h"
#include "GameSettings.h"
#include "Shell.h"
#include <stdio.h>
#include <string.h>

int HandlerMPProfile::m_lastProfile = 0;
static int g_bAutoJumpToKeyboard = 1;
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

void HandlerMPProfile::HandleTick() {
    InSelection();
    CMemoryCard::Device::Update(false);
    if (CMemoryCard::Device::ChangeOfState()) {
        static const unsigned long uDEVICE_CHANGED = FEHashUpper("Device Changed");
        QueueMessage(uDEVICE_CHANGED);
    }
}

int HandlerMPProfile::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    static const unsigned long uDEVICE_CHANGED = FEHashUpper("Device Changed");
    static const unsigned long uSETUP_MENU = FEHashUpper("Setup Menu");
    static const unsigned long uSCROLL_UP = FEHashUpper("Game Scroll Up");
    static const unsigned long uSCROLL_DOWN = FEHashUpper("Game Scroll Down");
    static const unsigned long uLOAD_PROFILE = FEHashUpper("Game Load Selected Profile");
    static const unsigned long uNO_PROFILES = FEHashUpper("Game No Profiles");
    static const unsigned long uAPPEAR = FEHashUpper("Appear");
    static const unsigned long uDISAPPEAR = FEHashUpper("Disappear");
    static const unsigned long uIDLE = FEHashUpper("Idle");
    static const unsigned long uHIDE = FEHashUpper("Hide");
    static const unsigned long uHIGHLIGHT = FEHashUpper("Highlight");
    static const unsigned long uSHOW = FEHashUpper("Show");
    static const unsigned long uLOADWAIT = FEHashUpper("Load Wait");
    static const unsigned long uPROFILENAME = FEHashUpper("Profile Name");
    static const unsigned long uMEMCARDNAME = FEHashUpper("Memcard Name");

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
            static FEWideString deviceName;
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

void HandlerMPProfile::Execute(const char *name, unsigned int size) {
    if (m_lastProfile < 256) {
        SProfileScanEntry *entry = &m_profiles[m_lastProfile];
        strncpy(entry->name, name, 8);
        entry->name[8] = 0;
        entry->size = size;
        m_lastProfile++;
    }
}
HandlerMPProfile::~HandlerMPProfile() {}
