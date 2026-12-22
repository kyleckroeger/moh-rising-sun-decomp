// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerCoopGameOptions : public PackageHandler {
  public:
    static unsigned int mSaveSlot;
    int Init(const char *);
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void SetOptionsProperties();
    int ShowOption(const char **, unsigned int, unsigned int);
    int GetNextEntryInSequence(int *, unsigned int, int, int);
    FEObject *mapNumberText; // +0x50
};
