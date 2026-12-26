// The language selection screen. Scoped view; see docs/Frontend.md.
#ifndef GAME_SAVE_GAME_LANGUAGE_SCREEN_H
#define GAME_SAVE_GAME_LANGUAGE_SCREEN_H
#pragma interface
#include "SaveGamePopup.h"
class CSaveGameLanguageScreen : public CSaveGamePopup {
  public:
    static CSaveGameLanguageScreen *Instance();
    CSaveGameLanguageScreen();
    ~CSaveGameLanguageScreen();
    void SelectLanguage();
    void OnUIEvent(unsigned int, FEObject *);
    void OnSoundEvent(unsigned int, FEObject *);
    int GetLocaleID(int);
    int GetButtonName(int);
    unsigned long buttonHashes[5]; // +0x20; "Language Button %d".
    int languages[5];              // +0x34; language codes, one per button.
    unsigned char unknown_48[4];
    int idleFrames;                // +0x4c; the movie plays after 900 frames here.
};
#endif
