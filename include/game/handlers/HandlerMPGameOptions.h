// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerMPGameOptions : public PackageHandler {
  public:
    int Init(const char *);
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    static void BalanceTeam();
    static int mBalanceOnce;
    unsigned char unknown_50[92 - 0x50];
};
