// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "PackageHandlers.h"
#include "GameSettingsViews.h"
#include "handlers/CoopOptionLabels.h"

void HandlerCoopGameOptions::SetOptionsProperties() {
    const char *friendlyFire[] = {"FFOn", "FFOff"};
    ShowOption(friendlyFire, 2, !g_GameSettings.profile->friendlyFire);
    MPSetup()->flags &= ~0x20000000;
    const char *split[] = {"SplitAuto", "SplitVertical", "SplitHorizontal"};
    ShowOption(split, 3, MPSetup()->flags & 0x20000000 ? 0 : MPSetup()->flags & 0x10000000 ? 1 : 2);
    const char *health[] = {"ShareHealthOn", "ShareHealthOff"};
    ShowOption(health, 2, !(MPSetup()->flags & 0x04000000));
    const char *ammo[] = {"ShareAmmoOn", "ShareAmmoOff"};
    ShowOption(ammo, 2, !(MPSetup()->flags & 0x02000000));
}

int HandlerCoopGameOptions::ShowOption(const char **names, unsigned int count, unsigned int selected) {
    if (selected >= count) return 0;
    while (count--) SetScript(package, names[count], "Hide");
    SetScript(package, names[selected], show.name);
    return 1;
}
