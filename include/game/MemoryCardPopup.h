// The memory card message box. Scoped view; see docs/Frontend.md.
#ifndef GAME_MEMORY_CARD_POPUP_H
#define GAME_MEMORY_CARD_POPUP_H
#pragma interface
#include "SaveGamePopup.h"
class CMemoryCardPopup : public CSaveGamePopup {
  public:
    static void InitClass();
    static void ShutdownClass();
    static CMemoryCardPopup *Instance();
    CMemoryCardPopup();
    ~CMemoryCardPopup();
    void OnUIEvent(unsigned int, FEObject *);
    void OnSoundEvent(unsigned int, FEObject *);
    void OnPush();
    void HideSelections();
    void ShowSelections();
    // PCUw records a wide-character ABI whose original source spelling is unknown.
    void Display(const unsigned short *, const unsigned short *, const unsigned short *, const unsigned short *, const unsigned short *) asm("Display__16CMemoryCardPopupPCUwN41");
    void RequestReply();
    int GetReply();
    static CMemoryCardPopup *s_pInstance;
    int waitingForReply;  // +0x20
    int replied;          // +0x24
    int reply;            // +0x28
    FEString *message;    // +0x2c
    FEString *labels[4];  // +0x30; "Label%d".
    int selectable[4];    // +0x40
};
#endif
