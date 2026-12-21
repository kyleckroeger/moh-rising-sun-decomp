// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerOnlineKeyboard : public HandlerVirtualKeyboard {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    char *GetMyString();
    int GetStringLength();
    int cursor;    // +0x50
    char text[20]; // +0x54
};
