// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
#include "PackageHandlers.h"
#include "Objectives.h"
#include <stdio.h>
#include "GameSettings.h"
#include "MemoryCardDevice.h"
#include "PauseMenu.h"
HandlerSaveProfile::HandlerSaveProfile() {
    unknown_54 = 1;
    unknown_50 = 1;
    g_GameSettings.RememberProfileDevices();
    g_hMemoryCard->TellTheGamecubeToShutUp(true);
}
HandlerSaveProfile::~HandlerSaveProfile() {
    if (g_PauseScreen.inMenu) {
        g_GameSettings.RestoreProfileDevices();
    }
    g_hMemoryCard->TellTheGamecubeToShutUp(false);
}

extern unsigned long uARROW_UP, uARROW_DOWN;
extern int g_bCoopMultiplayer;

void HandlerSaveProfile::SetDeviceText(unsigned int index) {
    int up = 0, down = 0;
    if (index != 0xbad) {
        const CMemoryCard::Device *device = g_hMemoryCard->GetDevice(index);
        SetObjectString(package, "DeviceName", (const unsigned short *)device->GetName());
        SetObjectString(package, "FreeSpace", device->GetStatusText());
    } else {
        const char *missing = g_pPopUpMessageHandler->tables[0].GetString(1137);
        if (missing) SetObjectString(package, "DeviceName", missing);
        SetObjectString(package, "FreeSpace", "");
    }
    unsigned int i = g_hMemoryCard->GetDeviceCount();
    while (i--) {
        const CMemoryCard::Device *device = g_hMemoryCard->GetDevice(i);
        if (device && device->IsAvailable()) {
            down = 1;
            up = 1;
            break;
        }
    }
    SetScript(package, uARROW_UP, up ? "Init" : "Hide");
    SetScript(package, uARROW_DOWN, down ? "Init" : "Hide");
}

#ifdef DECOMP_COMPARE
void HandlerSaveProfile::HandleTick() {
    int player = (g_bCoopMultiplayer || g_Shell.inCoop) ? g_Shell.coopPausePlayer : 0;
    if (g_Shell.inCoop) {
        player = !shell->IsCoopOnTop(package->controlMask);
    } else if (g_Shell.inMultiplayer) {
        int slot = 0;
        player = package->controlMask;
        unsigned char players = g_Shell.coopJoinBits;
        for (int i = 0; i < 4; ++i) {
            if (players & (1 << i)) {
                int bit = 1 << i;
                if (player & bit) {
                    player = slot;
                    break;
                }
                ++slot;
            }
        }
    }
    CMemoryCard::Device::Update(unknown_54);
    unknown_54 = 0;
    SPlayerProfile *profile = g_GameSettings.GetProfile(player);
    int originalDevice = profile->device;
    if (unknown_50) {
        unknown_50 = 0;
        const char *format = g_pPopUpMessageHandler->tables[0].GetString(1081);
        if (format) {
            char message[256];
            sprintf(message, format, g_GameSettings.GetNameFromSettings(player));
            SetObjectString(package, "Message", message);
        }
        if (profile->device != 0xbad && !g_hMemoryCard->GetDevice(profile->device)->IsAvailable())
            profile->device = 0xbad;
        if (profile->device == 0xbad) {
            for (unsigned int i = 0; i < g_hMemoryCard->GetDeviceCount(); ++i) {
                if (g_hMemoryCard->GetDevice(i)->IsAvailable()) {
                    profile->device = i;
                    break;
                }
            }
        }
    }
    SetDeviceText(profile->device);
    if (profile->device != 0xbad && !g_hMemoryCard->GetDevice(profile->device)->IsAvailable()) {
        for (unsigned int i = 0; i < g_hMemoryCard->GetDeviceCount(); ++i) {
            if (g_hMemoryCard->GetDevice(i)->IsAvailable()) {
                profile->device = i;
                break;
            }
        }
    }
    if (profile->device != 0xbad && !g_hMemoryCard->GetDevice(profile->device)->IsAvailable()) {
        const char *missing = g_pPopUpMessageHandler->tables[0].GetString(1137);
        if (missing) SetObjectString(package, "DeviceName", missing);
        SetObjectString(package, "FreeSpace", "");
        profile->device = 0xbad;
        SetDeviceText(profile->device);
    }
    for (unsigned int i = 0; i < g_hMemoryCard->GetDeviceCount(); ++i) {
        if (g_hMemoryCard->GetDevice(i)->WasJustInserted()) {
            profile->device = i;
            SetDeviceText(i);
            break;
        }
    }
    if (g_GameFlow.levelIsShell || g_PauseScreen.inMenu) {
        int available = 0;
        for (unsigned int i = 0; i < g_hMemoryCard->GetDeviceCount(); ++i) {
            if (g_hMemoryCard->GetDevice(i)->IsAvailable()) {
                available = 1;
                break;
            }
        }
        if (!available) {
            profile->device = originalDevice;
            if (originalDevice == 0xbad) profile->device = 0;
            HandleSaveGameEvent(FEHashUpper("Game Save Current Profile"), 0);
            unknown_54 = 1;
        }
    }
}

extern unsigned long uSET_PROFILE asm("uSET_PROFILE.3540");
extern int uSET_PROFILEGuard asm("_.tmp_0.3541");
extern unsigned long uKEYBOARD_DONE asm("uKEYBOARD_DONE.3542");
extern int uKEYBOARD_DONEGuard asm("_.tmp_1.3543");
extern unsigned long uPROFILE_INVALID asm("uPROFILE_INVALID.3544");
extern int uPROFILE_INVALIDGuard asm("_.tmp_2.3545");
extern unsigned long uSAVE asm("uSAVE.3546");
extern int uSAVEGuard asm("_.tmp_3.3547");
extern unsigned long uDECLINE_SAVE asm("uDECLINE_SAVE.3548");
extern int uDECLINE_SAVEGuard asm("_.tmp_4.3549");
extern unsigned long uPREV_DEVICE asm("uPREV_DEVICE.3550");
extern int uPREV_DEVICEGuard asm("_.tmp_5.3551");
extern unsigned long uNEXT_DEVICE asm("uNEXT_DEVICE.3552");
extern int uNEXT_DEVICEGuard asm("_.tmp_6.3553");
extern unsigned long uDeviceSelectButton asm("uDeviceSelectButton.3554");
extern int uDeviceSelectButtonGuard asm("_.tmp_7.3555");
extern unsigned long uBACK asm("uBACK.3556");
extern int uBACKGuard asm("_.tmp_8.3557");

static inline void PlayDeviceSound(unsigned int count) {
    int found = 0;
    while (count--) {
        const CMemoryCard::Device *device = g_hMemoryCard->GetDevice(count);
        if (device && device->IsAvailable()) {
            found = 1;
            break;
        }
    }
    if (found) g_Shell.PlayShellSound((EShellSoundType)10);
}

int HandlerSaveProfile::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    if (!uSET_PROFILEGuard) {
        uSET_PROFILE = FEHashUpper("Set Profile");
        uSET_PROFILEGuard = 1;
    }
    if (!uKEYBOARD_DONEGuard) {
        uKEYBOARD_DONE = FEHashUpper("Keyboard Done");
        uKEYBOARD_DONEGuard = 1;
    }
    if (!uPROFILE_INVALIDGuard) {
        uPROFILE_INVALID = FEHashUpper("Profile Invalid");
        uPROFILE_INVALIDGuard = 1;
    }
    if (!uSAVEGuard) {
        uSAVE = FEHashUpper("Game Save Current Profile");
        uSAVEGuard = 1;
    }
    if (!uDECLINE_SAVEGuard) {
        uDECLINE_SAVE = FEHashUpper("Decline Save Profile");
        uDECLINE_SAVEGuard = 1;
    }
    if (!uPREV_DEVICEGuard) {
        uPREV_DEVICE = FEHashUpper("Previous Save Device");
        uPREV_DEVICEGuard = 1;
    }
    if (!uNEXT_DEVICEGuard) {
        uNEXT_DEVICE = FEHashUpper("Next Save Device");
        uNEXT_DEVICEGuard = 1;
    }
    if (!uDeviceSelectButtonGuard) {
        uDeviceSelectButton = FEHashUpper("DeviceSelectButton");
        uDeviceSelectButtonGuard = 1;
    }
    if (!uBACKGuard) {
        uBACK = FEHashUpper("Pad_Back");
        uBACKGuard = 1;
    }

    int player = (g_bCoopMultiplayer || g_Shell.inCoop) ? g_Shell.coopPausePlayer : 0;
    if (g_Shell.inCoop) {
        player = !shell->IsCoopOnTop(package->controlMask);
    } else if (g_Shell.inMultiplayer) {
        int joined = g_Shell.coopJoinBits;
        int slot = 0;
        player = package->controlMask;
        for (int i = 0; i < 4; ++i) {
            if ((joined >> i) & 1) {
                if (player & (1 << i)) {
                    player = slot;
                    break;
                }
                ++slot;
            }
        }
    }
    if (event == uBACK) {
        if (g_Shell.inMultiplayer || g_Shell.inCoop)
            engine->QueueMessage(FEHashUpper("Go Back MP"), 0, package, (FEObject *)-3, 0);
        else engine->QueueMessage(FEHashUpper("Go Back SP"), 0, package, (FEObject *)-3, 0);
    } else if (event == uSET_PROFILE || event == uKEYBOARD_DONE) {
        if (event == uKEYBOARD_DONE) {
            if (!g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].saveNamed) {
                engine->QueueMessage(FEHashUpper("Profile Invalid"), 0, package, (FEObject *)-4, 0);
            } else {
                const char *format = g_pPopUpMessageHandler->tables[0].GetString(1081);
                if (format) {
                    char message[256];
                    sprintf(message, format, g_GameSettings.GetNameFromSettings(player));
                    SetObjectString(package, "Message", message);
                }
            }
        } else if (!g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].saveNamed) {
            engine->QueueMessage(FEHashUpper("Push Virtual Keyboard"), 0, package, (FEObject *)-3, 0);
        }
    } else if (event == uPREV_DEVICE) {
        SPlayerProfile *profile = g_GameSettings.GetProfile(player);
        int count = g_hMemoryCard->GetDeviceCount();
        int start = profile->device == 0xbad ? count - 1 : profile->device - 1;
        profile->device = 0xbad;
        for (int i = start; i >= 0; --i) {
            if (g_hMemoryCard->GetDevice(i)->IsAvailable()) {
                profile->device = i;
                break;
            }
        }
        SetDeviceText(profile->device);
        PlayDeviceSound(count);
    } else if (event == uNEXT_DEVICE) {
        SPlayerProfile *profile = g_GameSettings.GetProfile(player);
        int count = g_hMemoryCard->GetDeviceCount();
        int start = profile->device == 0xbad ? 0 : profile->device + 1;
        profile->device = 0xbad;
        for (int i = start; i < count; ++i) {
            if (g_hMemoryCard->GetDevice(i)->IsAvailable()) {
                profile->device = i;
                break;
            }
        }
        SetDeviceText(profile->device);
        PlayDeviceSound(count);
    } else if (event == uDECLINE_SAVE) {
        g_Shell.savedProfilesCRC = g_GameSettings.GetProfilesCRCValue();
        g_GameSettings.RestoreSlotBackup();
        g_GameSettings.RestoreProfileDevices();
        if (g_PauseScreen.unknown_4) {
            if (g_bCoopMultiplayer) engine->QueuePackageSwitch("OutroSaveMenuCoop.fng", package);
            else engine->QueuePackageSwitch("OutroSaveMenu.fng", package);
        } else engine->QueuePackageSwitch("SaveSlotSelect.fng", package);
        return 0;
    } else if (event == uSAVE) unknown_54 = 1;

    g_hMemoryCard->TellTheGamecubeToShutUp(false);
    HandleSaveGameEvent(event, object);
    g_hMemoryCard->TellTheGamecubeToShutUp(true);
    return 0;
}
#endif
