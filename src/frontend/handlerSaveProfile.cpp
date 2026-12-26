// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "FEImage.h"
#include "PackageHandlers.h"
#include "Objectives.h"
#include <stdio.h>
#include "GameSettings.h"
#include "MemoryCardDevice.h"
#include "PauseMenu.h"

static const unsigned long uARROW_UP = FEHashUpper("UpArrow");
static const unsigned long uARROW_DOWN = FEHashUpper("DownArrow");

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

void HandlerSaveProfile::HandleTick() {
    unsigned int player = (g_bCoopMultiplayer || g_Shell.inCoop) ? g_Shell.coopPausePlayer : 0;
    if (g_Shell.inCoop) {
        player = !shell->IsCoopOnTop(package->controlMask);
    } else if (g_Shell.inMultiplayer) {
        int slot = 0;
        player = package->controlMask;
        unsigned char players = g_Shell.coopJoinBits;
        int i = 0;
        for (i = 0; i < 4; ++i) {
            if ((players >> i) & 1) {
                if (player & (1 << i)) {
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
                const CMemoryCard::Device *device = g_hMemoryCard->GetDevice(i);
                if (device->IsAvailable()) {
                    profile->device = i;
                    break;
                }
            }
        }
    }
    SetDeviceText(profile->device);
    if (profile->device != 0xbad && !g_hMemoryCard->GetDevice(profile->device)->IsAvailable()) {
        for (unsigned int i = 0; i < g_hMemoryCard->GetDeviceCount(); ++i) {
            const CMemoryCard::Device *device = g_hMemoryCard->GetDevice(i);
            if (device->IsAvailable()) {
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
            const CMemoryCard::Device *device = g_hMemoryCard->GetDevice(i);
            if (device->IsAvailable()) {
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
    static unsigned long uSET_PROFILE = FEHashUpper("Set Profile");
    static unsigned long uKEYBOARD_DONE = FEHashUpper("Keyboard Done");
    static unsigned long uPROFILE_INVALID = FEHashUpper("Profile Invalid");
    static unsigned long uSAVE = FEHashUpper("Game Save Current Profile");
    static unsigned long uDECLINE_SAVE = FEHashUpper("Decline Save Profile");
    static unsigned long uPREV_DEVICE = FEHashUpper("Previous Save Device");
    static unsigned long uNEXT_DEVICE = FEHashUpper("Next Save Device");
    static unsigned long uDeviceSelectButton = FEHashUpper("DeviceSelectButton");
    static unsigned long uBACK = FEHashUpper("Pad_Back");

    unsigned int player = (g_bCoopMultiplayer || g_Shell.inCoop) ? g_Shell.coopPausePlayer : 0;
    if (g_Shell.inCoop) {
        player = !shell->IsCoopOnTop(package->controlMask);
    } else if (g_Shell.inMultiplayer) {
        int joined = g_Shell.coopJoinBits;
        int slot = 0;
        player = package->controlMask;
        int i = 0;
        for (i = 0; i < 4; ++i) {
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
        int i = profile->device == 0xbad ? count - 1 : profile->device - 1;
        profile->device = 0xbad;
        for (; i >= 0; --i) {
            if (!g_hMemoryCard->GetDevice(i)->IsAvailable()) continue;
            profile->device = i;
            break;
        }
        SetDeviceText(profile->device);
        PlayDeviceSound(count);
    } else if (event == uNEXT_DEVICE) {
        SPlayerProfile *profile = g_GameSettings.GetProfile(player);
        int count = g_hMemoryCard->GetDeviceCount();
        int i = profile->device == 0xbad ? 0 : profile->device + 1;
        profile->device = 0xbad;
        for (; i < count; ++i) {
            if (!g_hMemoryCard->GetDevice(i)->IsAvailable()) continue;
            profile->device = i;
            break;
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
