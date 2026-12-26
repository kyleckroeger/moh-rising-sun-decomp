// CSaveGamePopup: a screen run by its own FEngine from inside the save and load flow. Scoped view; see docs/Frontend.md.
#ifndef GAME_SAVE_GAME_POPUP_H
#define GAME_SAVE_GAME_POPUP_H
#pragma interface
#include "CUIObject.h"
class FEngine;
class FEString;
class CFengInterface;
class CSprite;
class CSaveGamePopup : public CUIObject {
  public:
    static int IsBackgroundEnabled();
    static void EnableBackground();
    static void DisableBackground();
    CSaveGamePopup(const char *);
    virtual ~CSaveGamePopup();
    void Update(float);
    void Draw();
    void ProcessUIEvent(unsigned int, unsigned int, FEObject *, FEPackage *);
    void ProcessSoundEvent(unsigned int, unsigned int, FEObject *, FEPackage *);
    virtual void OnUIEvent(unsigned int, FEObject *);
    virtual void OnSoundEvent(unsigned int, FEObject *);
    virtual void OnPush();
    void Push();
    void Pop();
    void Wait();
    // PCUw is a 16-bit wide-character ABI; original source spelling is unknown.
    void SetString(FEString *, const unsigned short *, bool) asm("SetString__14CSaveGamePopupP8FEStringPCUwb");
    FEngine *engine;     // +0x04
    CFengInterface *interface; // +0x08
    FEPackage *package;  // +0x0c
    CSprite *sprite;      // +0x10
    int unknown_14;      // +0x14; cleared by construction and Push.
    int displayed;       // +0x18; Display sets it, OnPush clears it.
    unsigned char unknown_1c[4];
};
#endif
