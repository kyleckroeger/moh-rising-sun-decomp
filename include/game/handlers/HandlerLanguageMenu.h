// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerLanguageMenu : public PackageHandler {
  public:
    HandlerLanguageMenu();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int selected;     // +0x50; 1-based, as SetObjectListIndex takes it.
    int languages[6]; // +0x54; [0] is unused, the constructor fills 1 to 5 and HandleEvent reads from 1.
};
