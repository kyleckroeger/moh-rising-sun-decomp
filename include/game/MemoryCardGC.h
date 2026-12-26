// The game's memory-card operations on the library Realmc; see docs/research/save-flow.md.
// Class and method names come from the symbol table; member names are inferred.
#ifndef GAME_MEMORY_CARD_GC_H
#define GAME_MEMORY_CARD_GC_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "MemoryCardDevice.h"
#include "CardScanTask.h"
#include "Realmc.h"
class CMemoryCardGC : public CMemoryCard {
  public:
    CMemoryCardGC();
    virtual ~CMemoryCardGC();
    void Init();
    virtual void TellTheGamecubeToShutUp(bool);
    virtual void IssueStart();
    virtual int CheckStart();
    virtual void IssueSave(const char *, unsigned int);
    virtual int CheckSave();
    virtual int SaveSuccessful() const { return saveSuccess; }
    virtual void IssueLoad(const char *, unsigned int);
    virtual int CheckLoad();
    virtual int LoadSuccessful() const { return loadSuccess; }
    virtual void IssueScan(ScanTask &, const Device *);
    virtual int CheckScan();
    virtual void ProcessReply(unsigned int);
    virtual int DefaultReply() const { return defaultReply; }
    virtual int DeclinedToSave() const { return 0; }
    void DisplayTRCMessage(const Realmc::Message *);
    bool IsOurs(const Realmc::Message::DetailInfo::FileInfo &) const;
    Realmc::Interface *interface;                  // +0x08
    Realmc::StartGameInfo startInfo;               // +0x0c
    Realmc::FileInfo fileInfo;                     // +0x58
    int saveSuccess, loadSuccess, operationActive; // +0x88
    ScanTask *scanTask;                            // +0x94
    const Device *scanDevice;                      // +0x98
    Realmc::OpenFileDescriptor *descriptor;        // +0x9c
    int defaultReply;                              // +0xa0
};
#endif
