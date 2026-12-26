// Included through PackageHandlers.h. See docs/Frontend.md.
class HandlerProfileSelect : public PackageHandler, public CMemoryCard::ScanTask {
  public:
    HandlerProfileSelect();
    static void InSelection();
    void HandleTick();
    static void InKeyboard();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void Execute(const char *, unsigned int);
    int profileCount;                // +0x54; the entries Execute has filled.
    int unknown_58;                  // +0x58; the constructor clears it.
    SProfileScanEntry profiles[256]; // +0x5c
    unsigned long groupHashes[6];    // +0x105c; "Profile Group %d".
};
