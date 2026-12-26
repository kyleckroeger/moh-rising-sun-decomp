// The profile name keyboard. Scoped view; see docs/Frontend.md.
#ifndef GAME_SAVE_GAME_KEYBOARD_POPUP_H
#define GAME_SAVE_GAME_KEYBOARD_POPUP_H
#pragma interface
#include "SaveGamePopup.h"
class CSaveGameKeyboardPopup : public CSaveGamePopup {
  public:
    static CSaveGameKeyboardPopup *Instance();
    static void Shutdown();
    CSaveGameKeyboardPopup();
    ~CSaveGameKeyboardPopup();
    void CreateName();
    void OnUIEvent(unsigned int, FEObject *);
    void OnSoundEvent(unsigned int, FEObject *);
    void AddToNameString(char *, char);
    void BackspaceNameString(char *);
    void LocalizeString(const char *, const char *);
    static CSaveGameKeyboardPopup *m_sInstance;
    char name[9];        // +0x20; eight characters and a terminator.
    unsigned char unknown_29[3];
    int nameStarted;      // +0x2c; the first letter replaces the default name.
};
#endif
