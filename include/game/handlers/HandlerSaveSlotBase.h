// Included through PackageHandlers.h. The save and load slot screens share this base; the callbacks
// are inline and handlerSaveSlotBase.cpp holds their only copy.
#pragma interface
class HandlerSaveSlotBase : public PackageHandler {
  public:
    HandlerSaveSlotBase();
    ~HandlerSaveSlotBase();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int HandleSoundEvent(unsigned int, FEObject *);
    virtual void OnCancel() {}
    virtual void OnAccept() {}
    virtual void OnPush() {}
    virtual void OnPop() {}
    void Refresh();
    int GetSelection() const;
    int IsValidLoadGameType(int);
    static void Push(const char *);
    static void Swap(const char *, FEPackage *);
    void Pop();
};
