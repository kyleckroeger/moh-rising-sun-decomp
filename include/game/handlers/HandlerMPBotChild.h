// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerMPBotChild : public PackageHandler {
  public:
    int Init(const char *);
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int editing, column, row, player; // Names inferred from event handling.
};
