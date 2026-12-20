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
#endif
