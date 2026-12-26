// SaveGameKeyboardPopup.cpp: the profile name keyboard. See docs/Frontend.md and docs/research/save-popups.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include "FEGroup.h"
#include "CRC.h"
#include "SaveGamePopups.h"

static int g_eResponse = 0;
CSaveGameKeyboardPopup *CSaveGameKeyboardPopup::m_sInstance = 0;

CSaveGameKeyboardPopup *CSaveGameKeyboardPopup::Instance() {
    if (!m_sInstance) {
        m_sInstance = new ("source/SaveGame/SaveGameKeyboardPopup.cpp:47") CSaveGameKeyboardPopup;
    }
    return m_sInstance;
}
void CSaveGameKeyboardPopup::Shutdown() {
    if (m_sInstance) {
        delete m_sInstance;
        m_sInstance = 0;
    }
}
CSaveGameKeyboardPopup::CSaveGameKeyboardPopup() : CSaveGamePopup("ProfileNameEntry.fng") { nameStarted = 0; }
CSaveGameKeyboardPopup::~CSaveGameKeyboardPopup() {}

void CSaveGameKeyboardPopup::CreateName() {
    g_PauseScreen.BeginSaving(); Push();
    static unsigned long message = FEHashUpper("Reset");
    engine->QueueMessage(message, 0, 0, 0, 0);
    g_eResponse = 0;
    do { Wait(); } while (!g_eResponse);
    Pop(); g_PauseScreen.inMenu = 0;
}

void CSaveGameKeyboardPopup::OnUIEvent(unsigned int event, FEObject *) {
    if (event == FEHashUpper("A")) AddToNameString(name, 'A');
    else if (event == FEHashUpper("B")) AddToNameString(name, 'B');
    else if (event == FEHashUpper("C")) AddToNameString(name, 'C');
    else if (event == FEHashUpper("D")) AddToNameString(name, 'D');
    else if (event == FEHashUpper("E")) AddToNameString(name, 'E');
    else if (event == FEHashUpper("F")) AddToNameString(name, 'F');
    else if (event == FEHashUpper("G")) AddToNameString(name, 'G');
    else if (event == FEHashUpper("H")) AddToNameString(name, 'H');
    else if (event == FEHashUpper("I")) AddToNameString(name, 'I');
    else if (event == FEHashUpper("J")) AddToNameString(name, 'J');
    else if (event == FEHashUpper("K")) AddToNameString(name, 'K');
    else if (event == FEHashUpper("L")) AddToNameString(name, 'L');
    else if (event == FEHashUpper("M")) AddToNameString(name, 'M');
    else if (event == FEHashUpper("N")) AddToNameString(name, 'N');
    else if (event == FEHashUpper("O")) AddToNameString(name, 'O');
    else if (event == FEHashUpper("P")) AddToNameString(name, 'P');
    else if (event == FEHashUpper("Q")) AddToNameString(name, 'Q');
    else if (event == FEHashUpper("R")) AddToNameString(name, 'R');
    else if (event == FEHashUpper("S")) AddToNameString(name, 'S');
    else if (event == FEHashUpper("T")) AddToNameString(name, 'T');
    else if (event == FEHashUpper("U")) AddToNameString(name, 'U');
    else if (event == FEHashUpper("V")) AddToNameString(name, 'V');
    else if (event == FEHashUpper("W")) AddToNameString(name, 'W');
    else if (event == FEHashUpper("X")) AddToNameString(name, 'X');
    else if (event == FEHashUpper("Y")) AddToNameString(name, 'Y');
    else if (event == FEHashUpper("Z")) AddToNameString(name, 'Z');
    else if (event == FEHashUpper("1")) AddToNameString(name, '1');
    else if (event == FEHashUpper("2")) AddToNameString(name, '2');
    else if (event == FEHashUpper("3")) AddToNameString(name, '3');
    else if (event == FEHashUpper("4")) AddToNameString(name, '4');
    else if (event == FEHashUpper("5")) AddToNameString(name, '5');
    else if (event == FEHashUpper("6")) AddToNameString(name, '6');
    else if (event == FEHashUpper("7")) AddToNameString(name, '7');
    else if (event == FEHashUpper("8")) AddToNameString(name, '8');
    else if (event == FEHashUpper("9")) AddToNameString(name, '9');
    else if (event == FEHashUpper("0")) AddToNameString(name, '0');
    else if (event == FEHashUpper(".")) AddToNameString(name, '.');
    else if (event == FEHashUpper("@")) AddToNameString(name, '@');
    else if (event == FEHashUpper("Underscore")) AddToNameString(name, '_');
    else if (event == FEHashUpper("Backspace")) BackspaceNameString(name);
    else if (event == FEHashUpper("Clear Profile Name")) name[0] = 0;
    else if (event == FEHashUpper("Text Entry Done")) {
        if (strlen(name)) {
            g_GameSettings.CopyNameIntoSettings(name, 0);
            g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].saveNamed = 1;
            g_eResponse = 1;
        }
    } else if (event == FEHashUpper("Text Entry Setup")) {
        nameStarted = 0;
        char buffer[32];
        sprintf(buffer, "PLAYER1_CAPS");
        // Convert reuses the localization key buffer for its output.
        char *label = buffer;
        FEWideString *text = g_Shell.localizer->GetString(label, 0);
        sprintf(name, "%s", text->Convert(label));
        LocalizeString("DPad text", "CHANGE");
        LocalizeString("X button text", "CONFIRM");
        LocalizeString("Tri button text", "BACK");
        LocalizeString("New Profile Name", "NEW_PROFILE_NAME");
    } else if (event == FEHashUpper("Game Name Aborted")) g_eResponse = 1;
    else printf("Unknown text event\n");
    FEString *string = (FEString *)package->FindObjectByName("Profile Name text");
    string->text = name; string->flags |= 0x400000;
}

inline SoundEvent::SoundEvent() : emitter(0), listener(0), field_08(0), field_1c(0) {
    int i = 3;
    int zero = 0;
    int *p = field_10;
    for (; i != 0; --i)
        *p++ = zero;
    field_0c = 0.0f;
}
inline SoundAliasEvent::SoundAliasEvent() : SoundEvent(), alias(0) {}
static inline void SetAlias(SoundAliasEvent &event, const char *name) { event.alias = GetStringCRC(name); }
void CSaveGameKeyboardPopup::OnSoundEvent(unsigned int event, FEObject *) {
    SoundAliasEvent sound;
    if (event == FEHashUpper("Button_Highlight")) {
        SetAlias(sound, "MenuSelect");
        sound.SendEvent();
    } else if (event == FEHashUpper("Button_Pressed")) {
        SetAlias(sound, "Pause");
        sound.SendEvent();
    }
}
void CSaveGameKeyboardPopup::AddToNameString(char *name, char letter) {
    if (!nameStarted) {
        name[0] = 0;
        nameStarted = 1;
    }
    int length = strlen(name);
    if (length < 8) {
        name[length] = letter;
        name[length + 1] = 0;
    }
}
void CSaveGameKeyboardPopup::BackspaceNameString(char *name) {
    int length = strlen(name);
    if (length > 0) {
        name[length - 1] = 0;
    }
}
void CSaveGameKeyboardPopup::LocalizeString(const char *object, const char *label) {
    FEString *string = (FEString *)package->FindObjectByName(object);
    if (string) {
        FEWideString *text = g_Shell.localizer->GetString(label, 0);
        string->text = text->text;
        string->flags |= 0x00400000;
    }
}
