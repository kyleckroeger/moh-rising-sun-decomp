// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
#include "PackageHandlers.h"
#include "GameSettings.h"
#include <stdio.h>

// The original label storage is shared by the screen's Init and update methods.
template <int N> struct MenuLabel { char name[N]; };
static const MenuLabel<16> timeText __attribute__((section(".rodata.timeText"))) = {"TimeLimitText"};
static const MenuLabel<8> show __attribute__((section(".rodata.show"))) = {"Show"};
static const MenuLabel<16> killText __attribute__((section(".rodata.killText"))) = {"KillLimitText"};
static const MenuLabel<8> ffOn __attribute__((section(".rodata.ffOn"))) = {"FFOn"};
static const MenuLabel<8> ffOff __attribute__((section(".rodata.ffOff"))) = {"FFOff"};

static inline void UpdateNumber(FEStringObject *field, const char *value) {
    field->text = value;
    field->flags |= 0x400000;
}

void HandlerMPGameOptions::SetOptionsProperties() {
    char text[8];
    if (!g_GameSettings.profile->players[0].scoreLimit) {
        SetScript(package, "KillLimitUnlimitedText", show.name);
        SetScript(package, killText.name, "Hide");
    } else {
        SetScript(package, "KillLimitUnlimitedText", "Hide");
        SetScript(package, killText.name, show.name);
        sprintf(text, "%i", g_GameSettings.profile->players[0].scoreLimit);
        UpdateNumber(killLimit, text);
        killLimit->flags |= 0x400000;
    }
    if (!g_GameSettings.profile->players[0].unknown_0) {
        SetScript(package, "TimeLimitUnlimitedText", show.name);
        SetScript(package, timeText.name, "Hide");
        SetScript(package, "MinutesText", "Hide");
    } else {
        SetScript(package, "TimeLimitUnlimitedText", "Hide");
        SetScript(package, timeText.name, show.name);
        SetScript(package, "MinutesText", show.name);
        // The target assigns the kill limit first, then overwrites it below.
        sprintf(text, "%i", g_GameSettings.profile->players[0].scoreLimit);
        UpdateNumber(timeLimit, text);
        timeLimit->flags |= 0x400000;
    }
    sprintf(text, "%i", g_GameSettings.profile->players[0].unknown_0);
    UpdateNumber(timeLimit, text);
    timeLimit->flags |= 0x400000;
    if (g_GameSettings.profile->friendlyFire) {
        SetScript(package, ffOn.name, show.name);
        SetScript(package, ffOff.name, "Hide");
    } else {
        SetScript(package, ffOn.name, "Hide");
        SetScript(package, ffOff.name, show.name);
    }
    if (g_Shell.inMultiplayer) {
        if (g_GameSettings.profile->teams) {
            SetScript(package, "TeamDeathmatch", show.name);
            SetScript(package, "FreeForAll", "Hide");
        } else {
            SetScript(package, "TeamDeathmatch", "Hide");
            SetScript(package, "FreeForAll", show.name);
        }
    }
}
