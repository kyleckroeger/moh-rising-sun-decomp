// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-handlers.md.
#include "PackageHandlers.h"
#include "MemoryCardDevice.h"
#include "GameSettings.h"
#include <stdio.h>
#include <string.h>

extern unsigned long deviceChanged asm("uDEVICE_CHANGED.3351");
extern int deviceChangedGuard asm("_.tmp_0.3352");

void HandlerCoopProfile::HandleTick() {
    CMemoryCard::Device::Update(false);
    if (CMemoryCard::Device::ChangeOfState()) {
        if (!deviceChangedGuard) {
            unsigned long id = FEHashUpper("Device Changed");
            deviceChanged = id;
            deviceChangedGuard = 1;
        }
        QueueMessage(deviceChanged);
    }
}

int HandlerCoopProfile::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    if (event == FEHashUpper("Setup Menu")) {
        CMemoryCard::Device::Update(true);
        for (unsigned int i = 0; i < g_hMemoryCard->GetDeviceCount(); ++i) {
            if (g_hMemoryCard->GetDevice(i)->IsAvailable())
                g_hMemoryCard->ScanVisibly(*this, i);
        }
        if (!m_numProfiles) {
            engine->QueueMessage(FEHashUpper("Game No Profiles"), 0, package, (FEObject *)-3, 0);
        } else {
            SPlayerProfile *profile = g_GameSettings.GetProfile(controlMask - 1);
            for (unsigned int j = 0; j < m_numProfiles; ++j) {
                if (!strcmp(m_profiles[j].name, profile->name)) {
                    printf("== from settings = %s  from card == %s\n", profile->name, m_profiles[j].name);
                    selection = j - 1;
                    break;
                }
            }
        }
    } else if (event == FEHashUpper("Device Changed")) {
        // Acknowledged without repeating the initial scan.
    } else if (event == FEHashUpper("Get Profile Name")) {
        if (m_numProfiles) SetObjectString(package, "ProfileNameText", m_profiles[selection].name);
    } else if (event == FEHashUpper("Next Profile")) {
        printf("<<<<<<<< profile # %i>>>>>>>\n", selection);
        if (++selection >= (int)m_numProfiles) selection = 0;
    } else if (event == FEHashUpper("Previous Profile")) {
        if (--selection < 0) selection = m_numProfiles - 1;
    } else if (event == FEHashUpper("Game Load Selected Profile")) {
        if (m_numProfiles) {
            SPlayerProfile *profile = g_GameSettings.GetProfile(selection);
            if (g_hMemoryCard->Load(m_profiles[selection].name, m_profiles[selection].size, *profile))
                engine->QueueMessage(FEHashUpper("Game Load Successful"), 0, package, (FEObject *)-3, 0);
            else
                engine->QueueMessage(FEHashUpper("Game Load Failed"), 0, package, (FEObject *)-3, 0);
        }
    } else if (event == FEHashUpper("Coop Profile Selected")) {
        printf("player  is %i \n", controlMask);
        if (controlMask == 1) {
            m_player1_profile_index = selection;
            engine->QueuePackageSwitch("CoopWaiting.fng", package);
        } else {
            m_player2_profile_index = selection;
            engine->QueuePackageSwitch("CoopWaiting2.fng", package);
        }
    } else if (event == FEHashUpper("Create Profile Name")) {
        if (controlMask == 1) m_create_player1 = 1;
        else m_create_player2 = 1;
    } else if (event == FEHashUpper("Back to Main Menu")) {
        FEPackage *other = (FEPackage *)package->prev;
        unsigned long hash = other->hash;
        if (hash != FEHashUpper("CoopSelectProfile.fng"))
            other = (FEPackage *)package->next;
        if (other) engine->UnloadPackage(other);
        if (package->parent) engine->UnloadPackage((FEPackage *)package->parent);
    } else {
        printf("Unknown event %x from package '%s'\n", event, package->name);
    }
    return 0;
}
