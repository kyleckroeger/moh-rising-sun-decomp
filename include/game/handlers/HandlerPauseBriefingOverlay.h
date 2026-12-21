// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerPauseBriefingOverlay : public PackageHandler {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int isHistory; // +0x50; which of the two screens is showing.
};
