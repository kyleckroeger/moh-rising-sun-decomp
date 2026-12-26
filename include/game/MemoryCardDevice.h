// The two memory-card slots as the game sees them; see docs/research/broad-source-sweep.md and
// docs/research/card-interface-lifecycle.md. Class, method and global names come from the symbol table and the virtual
// slots from the class table; member names are inferred.
#ifndef GAME_MEMORY_CARD_DEVICE_H
#define GAME_MEMORY_CARD_DEVICE_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "CardHandle.h"
#include "Realmc.h"
// CMCDevice's destructor stores no table of a base class, so this one declares no destructor.
struct CMemoryCard::Device {
    static int ChangeOfState();
    static void Update(bool);
    virtual const wchar_t *GetName() const = 0; // 16-bit characters; see CMemoryCard::Display.
    virtual int GetIndex() const = 0;
    virtual int IsAvailable() const = 0;
    virtual int WasJustInserted() const = 0;
    virtual int WasJustRemoved() const = 0;
    virtual void GetStats(unsigned int &, unsigned int &) const = 0;
    virtual int GetStatus() const = 0;
    virtual const char *GetStatusText() const = 0;
    virtual void IssueCache() = 0;
    virtual int CheckCache() = 0;
    virtual int IsSelectable() const = 0;
};
class CMCDevice : public CMemoryCard::Device {
  public:
    Realmc::Interface *interface; // +0x04
    Realmc::CardID card;          // +0x08
    int status;                   // +0x0c
    unsigned short name[64];      // +0x10
    unsigned int freeBlocks, totalBlocks; // +0x90; the second is the free directory entries, at most freeBlocks.
    mutable bool justInserted, justRemoved; // +0x98
    CMCDevice();
    CMCDevice(Realmc::Interface *, unsigned int, unsigned int);
#ifdef GAME_WHOLE_FILE
    virtual ~CMCDevice() {}
#else
    virtual ~CMCDevice();
#endif
    static void Init(Realmc::Interface *);
    static int GetCount();
    static CMCDevice *GetDevice(unsigned int);
    void Invalidate(bool);
    void Cache(bool);
    virtual const wchar_t *GetName() const;
    virtual int GetIndex() const;
    virtual int IsAvailable() const;
    virtual int WasJustInserted() const;
    virtual int WasJustRemoved() const;
#ifdef GAME_WHOLE_FILE
    virtual void GetStats(unsigned int &free, unsigned int &total) const {
        free = freeBlocks;
        total = totalBlocks;
    }
    virtual int GetStatus() const { return status; }
#else
    virtual void GetStats(unsigned int &, unsigned int &) const;
    virtual int GetStatus() const;
#endif
    virtual const char *GetStatusText() const;
    virtual void IssueCache();
    virtual int CheckCache();
    virtual int IsSelectable() const;
};
extern CardHandle g_hMemoryCard;
#endif
