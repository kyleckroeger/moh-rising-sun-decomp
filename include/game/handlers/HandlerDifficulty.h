// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
class HandlerDifficulty : public PackageHandler {
  public:
    HandlerDifficulty();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    unsigned long buttonHashes[3]; // +0x50; hashes of the three difficulty buttons' names.
};
