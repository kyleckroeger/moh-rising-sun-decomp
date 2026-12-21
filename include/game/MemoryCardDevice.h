// Target-derived scoped views; see docs/research/broad-source-sweep.md.
#ifndef GAME_MEMORY_CARD_DEVICE_H
#define GAME_MEMORY_CARD_DEVICE_H
#include "MemoryCard.h"
namespace Realmc {
class Interface;
}
struct CMemoryCard::Device {
    static int ChangeOfState();
    static void Update(bool);
    virtual const wchar_t *GetName() const = 0;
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
    virtual ~Device();
};
class CMCDevice {
  public:
    void *table;
    Realmc::Interface *interface;
    unsigned short slot, subslot;
    int status;
    union {
        char name[128];
        unsigned short wideName[64]; // +0x10, CMCDevice::IssueCache uses 16-bit characters.
    };
    unsigned int freeBlocks, totalBlocks;
    mutable bool justInserted, justRemoved;
    const char *GetName() const;
    int GetIndex() const;
    void Invalidate(bool);
    void Cache(bool);
    void IssueCache();
    int CheckCache();
    int IsAvailable() const;
    int WasJustInserted() const;
    int WasJustRemoved() const;
    static void Init(Realmc::Interface *);
    static int GetCount();
    static CMCDevice *GetDevice(unsigned int);
    const char *GetStatusText() const;
    int IsSelectable() const;
    void GetStats(unsigned int &, unsigned int &) const;
    int GetStatus() const;
};
extern CMCDevice gs_cards[2];
extern CMemoryCard *g_hMemoryCard;
#endif
