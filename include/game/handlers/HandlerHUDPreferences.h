// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerHUDPreferences : public PackageHandler {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int hudOn;      // +0x50; 0 automatic, 1 on.
    int crosshairs; // +0x54
    unsigned char unknown_58[4];
};
