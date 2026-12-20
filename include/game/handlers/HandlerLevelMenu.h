// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerLevelMenu : public PackageHandler {
  public:
    HandlerLevelMenu();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int selection; // +0x50; the constructor sets it to -1.
};
