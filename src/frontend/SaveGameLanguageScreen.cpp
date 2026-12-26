// SaveGameLanguageScreen.cpp: the language selection screen. See docs/Frontend.md and docs/research/save-popups.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include "SaveGameLanguageScreen.h"
#include "GameSettings.h"
#include "ShellManager.h"
#include "FEHash.h"
#include <stdio.h>

extern void *g_pMiscTextDatabase;
extern "C" {
void LOCALE_setstate(void *, int, int);
const wchar_t *LOCALE_getstr(void *, int);
}

static int g_eResponse = 0;

CSaveGameLanguageScreen *CSaveGameLanguageScreen::Instance() {
    static CSaveGameLanguageScreen p;
    return &p;
}

CSaveGameLanguageScreen::CSaveGameLanguageScreen() : CSaveGamePopup("LanguageSelect.fng") {
    for (int i = 0; i < 5; i++) {
        char name[40];
        sprintf(name, "Language Button %d", i);
        buttonHashes[i] = FEHashUpper(name);
    }
    languages[0] = 0;
    languages[1] = 2;
    languages[2] = 3;
    languages[3] = 6;
    languages[4] = 7;
    LOCALE_setstate(g_pMiscTextDatabase, 0, 0);
    idleFrames = 0;
}
CSaveGameLanguageScreen::~CSaveGameLanguageScreen() {}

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

void CSaveGameLanguageScreen::OnUIEvent(unsigned int event, FEObject *object) {
    idleFrames = 0;
    static unsigned long uLANGUAGE_SELECTED = FEHashUpper("Language Selected");
    static unsigned long uSELECTLANGUAGETEXT = FEHashUpper("Select Language text");
    static unsigned long uUPDATESCREEN = FEHashUpper("Update Screen");
    static unsigned long uCONFIRM = FEHashUpper("Confirm text");
    if (event == uLANGUAGE_SELECTED) {
        int i;
        for (i = 0; i < 5; ++i)
            if (buttonHashes[i] == object->hash)
                break;
        g_GameSettings.Set_Language((ELanguages)languages[i]);
        g_eResponse = 1;
    } else if (event == uUPDATESCREEN) {
        int i;
        for (i = 0; i < 5; ++i)
            if (buttonHashes[i] == object->hash)
                break;
        LOCALE_setstate(g_pMiscTextDatabase, 0, GetLocaleID(i));
        FEString *string = (FEString *)package->FindObjectByHash(uSELECTLANGUAGETEXT);
        SetString(string, LOCALE_getstr(g_pMiscTextDatabase, 1), false);
        string = (FEString *)package->FindObjectByHash(uCONFIRM);
        SetString(string, LOCALE_getstr(g_pMiscTextDatabase, 2), false);
        for (int i = 0; i < 5; ++i) {
            string = (FEString *)package->FindObjectByHash(buttonHashes[i]);
            SetString(string, LOCALE_getstr(g_pMiscTextDatabase, GetButtonName(i)), false);
        }
    }
}

void CSaveGameLanguageScreen::OnSoundEvent(unsigned int, FEObject *) {}
int CSaveGameLanguageScreen::GetLocaleID(int button) {
    switch (languages[button]) {
    case 7:
        return 4;
    case 8:
        return 5;
    case 2:
        return 1;
    case 3:
        return 2;
    case 6:
        return 3;
    case 0:
    default:
        return 0;
    }
}
int CSaveGameLanguageScreen::GetButtonName(int button) {
    switch (languages[button]) {
    case 7:
        return 6;
    case 8:
        return 7;
    case 2:
        return 8;
    case 3:
        return 5;
    case 6:
        return 4;
    case 0:
    default:
        return 3;
    }
}
