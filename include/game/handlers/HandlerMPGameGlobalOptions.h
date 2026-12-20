// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerMPGameGlobalOptions : public HandlerMPGameOptions {
  public:
    int Init(const char *);
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int character; // +0x5c; the profile's character. Name inferred.
};
