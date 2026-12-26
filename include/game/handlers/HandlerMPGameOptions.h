// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerMPGameOptions : public PackageHandler {
  public:
    int Init(const char *);
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void BalanceTeam();
    static int mBalanceOnce;
    void SetOptionsProperties();
    int mapIndex; // +0x50
    FEString *killLimit; // +0x54
    FEString *timeLimit; // +0x58
};
