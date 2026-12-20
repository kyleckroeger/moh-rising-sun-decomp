// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerCustomController : public PackageHandler {
  public:
    HandlerCustomController();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void UpdateOneButtonUI(FEPackage *, int, short *, bool);
    int UpdateAllUIButtons();
    int FindKeyIndex(short, EShellButtonType);
    int FindButtonIndex(unsigned int);
    int GetNumKeyNames(EShellButtonType);
    int GetNumAssignableFunctions();
    int AssignToNextKeyIndex(int, int);
    int AreButtonsEqual(SFunctionNames *, SFunctionNames *);
    short buttons[14]; // +0x50; copied by GetControllerButtons.
    int profile;       // +0x6c; converted to a player ID for the name display.
};
