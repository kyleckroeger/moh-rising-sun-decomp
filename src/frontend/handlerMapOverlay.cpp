// AI-assisted GR8E69 reconstruction. See docs/research/frontend-options-handlers.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "GameSettings.h"
#include <stdio.h>

// The level each level hands over to, by its number; HandleEvent sets level 8's for co-op.
static signed char s_nextLevel[12] = {0, 11, 3, 4, 5, 7, 0, 8, 9, 0, 0, 2};

int HandlerMapOverlay::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    signed char *nextLevels = s_nextLevel;
    signed char last = 9;
    if (g_Shell.inCoop) last = 0;
    nextLevels[8] = last;
    int selected;
    if (event == FEHashUpper("Highlighted Level is 1")) selected = 1;
    else if (event == FEHashUpper("Highlighted Level is 2")) selected = 2;
    else if (event == FEHashUpper("Highlighted Level is 3")) selected = 3;
    else if (event == FEHashUpper("Highlighted Level is 4")) selected = 4;
    else if (event == FEHashUpper("Highlighted Level is 5")) selected = 5;
    else if (event == FEHashUpper("Highlighted Level is 6")) selected = 6;
    else if (event == FEHashUpper("Highlighted Level is 7")) selected = 7;
    else if (event == FEHashUpper("Highlighted Level is 8")) selected = 8;
    else if (event == FEHashUpper("Highlighted Level is 9")) selected = 9;
    else if (event == FEHashUpper("Highlighted Level is 10")) selected = 10;
    else if (event == FEHashUpper("Highlighted Level is 11")) selected = 11;
    else if (event == FEHashUpper("Query For Unlocked Levels")) {
        g_GameSettings.UnlockLevel(1, false);
        if (g_Shell.inCoop) {
            SetObjectString(package, "Coop Profile Name 1", g_GameSettings.GetNameFromSettings(0));
            SetObjectString(package, "Coop Profile Name 2", g_GameSettings.GetNameFromSettings(1));
        } else {
            SetObjectString(package, "Profile Name", g_GameSettings.GetNameFromSettings(0));
        }

        char name[16];
        sprintf(name, "Proxy Button XX");
        ShellManager *manager = &g_Shell;
        int level = 1;
        while (level) {
            int next = s_nextLevel[level];
            name[13] = level <= 9 ? '0' : '1';
            name[14] = level <= 9 ? '0' + level : '0' + level - 10;
            name[15] = 0;
            if (g_GameSettings.HasBeenUnlocked(level)) {
                FEObject *button = package->FindObjectByName(name);
                if (button) {
                    if (next) {
                        if (g_GameSettings.HasBeenUnlocked(next))
                            engine->QueueMessage(FEHashUpper("Show_Allied"), 0, package, button, 0);
                        else
                            engine->QueueMessage(FEHashUpper("Make_Active_Button"), 0, package, button, 0);
                    } else {
                        engine->QueueMessage(FEHashUpper("Make_Active_Button"), 0, package, button, 0);
                        if (g_GameSettings.GetPlayersFinishedLevelSuccessfully(manager->inCoop ? 5 : 1, level))
                            engine->QueueMessage(FEHashUpper("Show_Allied"), 0, package, button, 0);
                    }
                }
                EnableButton(package, name);
            } else {
                DisableButton(package, name);
            }
            level = next;
        }
        return 0;
    } else return 0;

    if (selected > 0) {
        g_Shell.selectedLevel = selected;
        int next = s_nextLevel[selected];
        if (next > 0 && g_GameSettings.HasBeenUnlocked(next))
            SetScript(package, "arrow_right", "Show");
        else
            SetScript(package, "arrow_right", "Hide");
        if (selected > 1)
            SetScript(package, "arrow_left", "Show");
        else
            SetScript(package, "arrow_left", "Hide");
    }
    return 0;
}
