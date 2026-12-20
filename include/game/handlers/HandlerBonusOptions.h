// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerBonusOptions : public PackageHandler {
  public:
    HandlerBonusOptions();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    bool GetCheatByIndex(int);
    void SetCheatByIndex(int, bool);
    bool ToggleCheatByIndex(int);
    unsigned long textHashes[12]; // +0x50
};
