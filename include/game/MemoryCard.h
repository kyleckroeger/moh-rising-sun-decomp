#ifndef GAME_MEMORYCARD_H
#define GAME_MEMORYCARD_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
// A scoped view of the memory card class. Class, method and global names come from the symbol
// table. Pure-virtual slot names follow the corresponding CMemoryCardGC overrides.
#ifdef GAME_WHOLE_FILE
#include "EALAResource.h"
#else
namespace EALA {
class Resource {
public:
    Resource() : field_00(0) {}
    virtual ~Resource();
    int field_00;
};
}
#endif

struct CardHandle;
class CMemoryCard : public EALA::Resource {
public:
    struct ScanTask;
    struct Device;
    static CardHandle Alloc();
    CMemoryCard();
    virtual ~CMemoryCard();
    virtual void TellTheGamecubeToShutUp(bool);
    virtual void IssueStart() = 0;
    virtual int CheckStart() = 0;
    virtual void IssueSave(const char *, unsigned int) = 0;
    virtual int CheckSave() = 0;
    virtual int SaveSuccessful() const = 0;
    virtual void IssueLoad(const char *, unsigned int) = 0;
    virtual int CheckLoad() = 0;
    virtual int LoadSuccessful() const = 0;
    virtual void IssueScan(ScanTask &, const Device *) = 0;
    virtual int CheckScan() = 0;
    virtual void IssueTRCScan(ScanTask &, const Device *);
    virtual int CheckTRCScan();
    virtual void ProcessReply(unsigned int) = 0;
    virtual int DefaultReply() const = 0;
    virtual int DeclinedToSave() const = 0;
    virtual int WasDataWritten() const;
    int IsBusy() const;
    void OnEnterInteractiveMode();
    int OnStartup();
    int Save(struct SPlayerProfile &);
    void Wait();
    bool ScratchpadDataOkay() const;
    void RequestReply();
    // The game was built with -fshort-wchar, which the PCUw symbol records; units that call this need it.
    void Display(const wchar_t *, const wchar_t *, const wchar_t *, const wchar_t *, const wchar_t *);
    void ScanVisibly(ScanTask &, int);
    int Load(const char *, unsigned int, struct SPlayerProfile &);
    void CancelReplyRequest();
    int WaitingForReply() const;
    void *GetTextDatabase() const;
    void *GetMiscTextDatabase() const;
    void *GetScratchpad() const;
    unsigned int GetScratchpadSize() const;
    static void Free(void *);
    void Cache(Device *);
    int GetDeviceCount() const;
    const Device *GetDevice(unsigned int) const;
};
#endif
