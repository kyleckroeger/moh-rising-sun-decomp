// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerMPGameOptions : public PackageHandler {
  public:
    int Init(const char *);
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    static void BalanceTeam();
    static int mBalanceOnce;
    void SetOptionsProperties();
    int mapIndex; // +0x50
    FEStringObject *killLimit; // +0x54
    FEStringObject *timeLimit; // +0x58
};
