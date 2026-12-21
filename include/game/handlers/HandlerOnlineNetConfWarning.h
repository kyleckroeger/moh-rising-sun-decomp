// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerOnlineNetConfWarning : public PackageHandler {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void LaunchNetConfigUtility();
};
