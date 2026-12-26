// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
class PackageHandlerMain : public PackageHandler {
  public:
    void HandleTick();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
};
