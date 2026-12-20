// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerNumPlayers : public PackageHandler {
  public:
    int Init(const char *);
    int HandleEvent(unsigned int, FEObject *, unsigned long);
};
