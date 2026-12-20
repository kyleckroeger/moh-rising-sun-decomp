// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerStatsScreen : public PackageHandler {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void CheckToSeeIfSpecialPearlStatsAreNeeded(bool);
    void UpdatePlayerStats(FEPackage *, bool, bool, bool, bool);
    int specialPearlStats; // +0x50
};
