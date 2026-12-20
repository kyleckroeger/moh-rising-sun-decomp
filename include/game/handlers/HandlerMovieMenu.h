// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerMovieMenu : public PackageHandler {
  public:
    HandlerMovieMenu();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    unsigned char unknown_50[0x78 - 0x50];
    unsigned long buttonHashes[11]; // +0x78
};
