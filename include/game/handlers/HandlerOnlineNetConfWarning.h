// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
class HandlerOnlineNetConfWarning : public PackageHandler {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void LaunchNetConfigUtility();
};
