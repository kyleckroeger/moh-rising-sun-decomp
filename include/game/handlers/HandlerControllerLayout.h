// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerControllerLayout : public PackageHandler {
  public:
    HandlerControllerLayout();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    unsigned long buttonHashes[5]; // +0x50; "Preset %d" then "Custom %d".
    int currentLayout;              // +0x64
    int savedLayout;                // +0x68; restored by Revert Config.
    int profile;                    // +0x6c
};
