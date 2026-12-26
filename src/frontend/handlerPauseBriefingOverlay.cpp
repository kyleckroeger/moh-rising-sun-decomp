// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "GameSettings.h"
#include <stdio.h>

extern int g_bCoopMultiplayer;
extern "C" int strcasecmp(const char *, const char *);
// Inferred inline helpers.
static inline FEWideString *Localize(ShellManager &shell, const char *name, unsigned long language) {
    return shell.localizer->GetString(name, language);
}
static inline void SetText(FEPackage *package, const char *name, const char *text) {
    FEString *object = (FEString *)package->FindObjectByName(name);
    object->text = text;
    object->flags |= 0x400000;
}
static inline void SetText(FEPackage *package, const char *name, FEWideString *text) {
    FEString *object = (FEString *)package->FindObjectByName(name);
    object->text = text->text;
    object->flags |= 0x400000;
}
int HandlerPauseBriefingOverlay::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    unsigned int language = GetCurrentLanguage();
    if (event == FEHashUpper("Setup Menu")) {
        const char *screen = package->name;
        if (!strcasecmp(screen, "BriefingOverlay.fng")) isHistory = 0;
        else if (!strcasecmp(screen, "HistoryOverlay.fng")) isHistory = 1;
        char label[32], name[32];
        unsigned char level = g_GameSettings.profile->saveData.level;
        for (int i = 1; i < 13; ++i) {
            bool briefing = !isHistory;
            if (briefing) {
                if (g_bCoopMultiplayer) sprintf(label, "BRIEFING_TEXT_COOP%d_%d", i, level);
                else sprintf(label, "BRIEFING_TEXT%d_%d", i, level);
            } else {
                sprintf(label, "HISTORY_TEXT%d_%d", i, level);
            }
            sprintf(name, "text %d", i);
            FEWideString *localized = Localize(g_Shell, label, language);
            if (localized) SetText(package, name, localized);
            else SetText(package, name, "");
        }
    }
    return 0;
}
