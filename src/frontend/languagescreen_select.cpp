// AI-assisted GR8E69 reconstruction; see docs/research/save-popups.md.
#include "SaveGamePopups.h"
extern int g_eResponse;
void CSaveGameLanguageScreen::SelectLanguage() {
    Push();
    g_eResponse = 0;
    ShellManager &shell = g_Shell;
    do {
        if (++idleFrames >= 900) {
            shell.PlayMovie(&shell.movies.demo, true);
            idleFrames = 0;
        }
        Wait();
    } while (!g_eResponse);
    Pop();
}
