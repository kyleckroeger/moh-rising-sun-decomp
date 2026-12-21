// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerOnlineOptions : public PackageHandler {
  public:
    HandlerOnlineOptions();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int IsSkinUnlocked(int);
    char FindNextUnlockedSkin(char, char, char, char);
    char primary;   // +0x50, selected skin indices.
    char alternate; // +0x51
    unsigned long americanHashes[15]; // +0x54; "AmericanA%d".
    unsigned long japaneseHashes[15]; // +0x90; "JapaneseA%d".
};
