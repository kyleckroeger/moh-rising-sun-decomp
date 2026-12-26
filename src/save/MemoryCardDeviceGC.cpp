// AI-assisted reconstruction from GR8E69 MemoryCardDeviceGC.cpp: the two memory-card slots and watching them for cards.
// See docs/research/broad-source-sweep.md and docs/research/card-interface-lifecycle.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include "MemoryCardDevice.h"
#include "Objectives.h"
#include <stdio.h>
extern "C" int CARDProbeEx(int, int *, int *);

static int gs_bChangeOfState = 0;
CMCDevice gs_cards[2];
static int gs_statusBefore[2];
static int gs_statusNow[2];

int CMemoryCard::Device::ChangeOfState() {
    int changed = gs_bChangeOfState;
    gs_bChangeOfState = 0;
    return changed;
}
void CMemoryCard::Device::Update(bool refresh) {
    if (g_hMemoryCard->IsBusy())
        return;
    if (gs_statusNow[0] != -1)
        gs_statusBefore[0] = gs_statusNow[0];
    if (gs_statusNow[1] != -1)
        gs_statusBefore[1] = gs_statusNow[1];
    gs_statusNow[0] = CARDProbeEx(0, 0, 0);
    gs_statusNow[1] = CARDProbeEx(1, 0, 0);
    if (refresh) {
        if (gs_statusNow[0] != -1)
            gs_statusBefore[0] = gs_statusNow[0];
        if (gs_statusNow[1] != -1)
            gs_statusBefore[1] = gs_statusNow[1];
        gs_cards[0].Cache(false);
        gs_cards[1].Cache(false);
    } else {
        bool changed0 = gs_statusNow[0] != gs_statusBefore[0] && gs_statusNow[0] != -1;
        bool changed1 = gs_statusNow[1] != gs_statusBefore[1] && gs_statusNow[1] != -1;
        gs_bChangeOfState = changed0 || changed1;
        if (changed0)
            gs_cards[0].Cache(true);
        if (changed1)
            gs_cards[1].Cache(true);
    }
}

CMCDevice::CMCDevice() : interface(0), status(1), justInserted(false), justRemoved(false) {}
CMCDevice::CMCDevice(Realmc::Interface *p, unsigned int index, unsigned int slot)
    : interface(p), status(1), freeBlocks(0), totalBlocks(0), justInserted(false),
      justRemoved(false) {
    card = Realmc::CardID(slot, 0);
}

void CMCDevice::Init(Realmc::Interface *p) {
    for (unsigned int i=0;i<2;i++) gs_cards[i]=CMCDevice(p,i>>1,i&1);
}

const wchar_t *CMCDevice::GetName() const { return (const wchar_t *)name; }

int CMCDevice::GetIndex() const { return this - gs_cards; }

void CMCDevice::Invalidate(bool removed) {
    justInserted = false;
    justRemoved = removed;
    status = 1;
}

void CMCDevice::Cache(bool inserted) {
    justInserted = inserted;
    g_hMemoryCard->Cache(this);
}

int CMCDevice::IsAvailable() const { return 1; }
int CMCDevice::WasJustInserted() const {
    int value = justInserted;
    justInserted = 0;
    return value;
}
int CMCDevice::WasJustRemoved() const {
    int value = justRemoved;
    justRemoved = 0;
    return value;
}
int CMCDevice::GetCount() { return 2; }
CMCDevice *CMCDevice::GetDevice(unsigned int index) { return gs_cards + index; }
const char *CMCDevice::GetStatusText() const {
    static char buffer[128];
    sprintf(buffer, " ");
    int message = 0;
    switch (status) {
    case 1:
        message = 1146;
        break;
    case 0:
        message = 1138;
        break;
    case 5:
        message = 1140;
        break;
    case 4:
        message = 1143;
        break;
    case 2:
        message = 1144;
        break;
    case 3:
        message = 1145;
        break;
    }
    if (message) {
        const char *format = g_pPopUpMessageHandler->tables[0].GetString(message);
        if (format)
            sprintf(buffer, format, totalBlocks, freeBlocks);
    }
    return buffer;
}
int CMCDevice::IsSelectable() const { return 1; }
