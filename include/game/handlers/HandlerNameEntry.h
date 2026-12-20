// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerNameEntry : public HandlerVirtualKeyboard {
  public:
    int Init(const char *);
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    char *GetMyString();
    int GetStringLength();
    int cursor;    // +0x50
    char text[12]; // +0x54
};
