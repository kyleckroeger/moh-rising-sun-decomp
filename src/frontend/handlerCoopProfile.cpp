// HandlerCoopProfile's setup; see docs/Frontend.md.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-handlers.md.
// HandlerCoopProfile's card scan callback; see docs/Frontend.md.
// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
// HandlerCoopProfile's destructor; see docs/Frontend.md.
#include "FEString.h"
#include "FEGroup.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "Shell.h"
#include "MemoryCardDevice.h"
#include "GameSettings.h"
#include <stdio.h>
#include <string.h>

int HandlerCoopProfile::m_player1_profile_index;
int HandlerCoopProfile::m_player2_profile_index;
int HandlerCoopProfile::m_create_player1;
int HandlerCoopProfile::m_create_player2;
unsigned int HandlerCoopProfile::m_numProfiles = 0;
SProfileScanEntry HandlerCoopProfile::m_profiles[256];

static inline void SetVector(FEVector3 &v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}
int HandlerCoopProfile::Init(const char *name) {
    g_Shell.inCoop = 1;
    selection = -1;
    FEObject *group = package->FindObjectByName("Quadrant Group");
    if (group) {
        FEVector3 top;
        SetVector(top, 0.0f, -120.0f, 100.0f);
        FEVector3 bottom;
        SetVector(bottom, 0.0f, 120.0f, 100.0f);
        int mask = package->controlMask;
        switch (mask) {
        case 1:
            group->SetPosition(top, false);
            m_player1_profile_index = -1;
            break;
        case 2:
            group->SetPosition(bottom, false);
            m_player2_profile_index = -1;
            break;
        }
        controlMask = mask;
        m_create_player1 = m_create_player2 = 0;
    }
    return PackageHandler::Init(name);
}


void HandlerCoopProfile::HandleTick() {
    CMemoryCard::Device::Update(false);
    if (CMemoryCard::Device::ChangeOfState()) {
        static unsigned long uDEVICE_CHANGED = FEHashUpper("Device Changed");
        QueueMessage(uDEVICE_CHANGED);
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

void HandlerCoopProfile::Execute(const char *name, unsigned int size) {
    if (m_numProfiles < 256) {
        SProfileScanEntry *entry = &m_profiles[m_numProfiles];
        strncpy(entry->name, name, 8);
        entry->size = size;
        m_numProfiles++;
    }
}

int Handler_2P_Menu::HandleEvent(unsigned int event, FEObject *object, unsigned long mask) {
    g_Shell.inCoop = 1;
    HandleSaveGameEvent(event, object); HandleFEngQueries(event, object);
    if (event == FEHashUpper("Setup Two Player Menu")) {
        DisableButton(package, "Special Features tab");
        SetScript(package, "MIssions Tab Continue", "Disappear");
        SPlayerProfile *p1 = g_GameSettings.GetProfile(0), *p2 = g_GameSettings.GetProfile(1);
        SetObjectString(package, "Profile1 Name text", p1->name);
        SetObjectString(package, "Profile2 Name text", p2->name);
        if (g_GameSettings.skuType == 1) {
            SetScript(package, "Language Button", "Show"); EnableButton(package, "Language Button");
        } else {
            SetScript(package, "Language Button", "Hide"); DisableButton(package, "Language Button");
        }
        if (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer()) {
            unsigned char players = 15; // The low four bits, one per controller.
            g_Shell.mpPlayerCount &= ~players;
            g_Shell.mpPlayerCount = g_GameSettings.profile->unknown_321e5 | g_Shell.mpPlayerCount;
            package->controlMask = g_Shell.mpPlayerCount;
        } else package->controlMask = g_Shell.coopJoinBits;
        package->controlMask = 15;
    } else if (event == FEHashUpper("Load Saved Game")) {
        if (g_Shell.inCoop) { g_Shell.coopPausePlayer = !shell->IsCoopOnTop(mask); package->controlMask = mask; }
    } else if (event == FEHashUpper("Goto Options") && g_Shell.inCoop) {
        g_Shell.coopPausePlayer = !shell->IsCoopOnTop(mask); package->controlMask = mask;
        engine->QueuePackageSwitch("Option_overlay.fng", package);
    }
    return 0;
}

HandlerCoopProfile::~HandlerCoopProfile() {}
