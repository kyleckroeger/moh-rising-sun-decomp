// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class PackageHandlerMain : public PackageHandler {
  public:
    void HandleTick();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
};
