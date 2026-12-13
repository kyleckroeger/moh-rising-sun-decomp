// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundManager.h"

#include "SoundBuss.h"

void DebugMsg(const char *, ...);

void cSoundBussMan::AddBuss(unsigned int crc, unsigned char *row, ColumnMap *columns, int count) {
    cSoundBuss *buss = FindBuss(crc);
    if (!buss) {
        buss = GetFreeSoundBuss();
        if (!buss) {
            DebugMsg("*************************************************************\n");
            DebugMsg("The Buss Schedule queue is full!\n");
            DebugMsg("the buss you tried to add is being dropped\n");
            DebugMsg("some investigation should be done as to why the queue is full\n");
            DebugMsg("the manager size is currently set to %d", 32);
            DebugMsg("*************************************************************\n");
            return;
        }
        buss->next = busses;
        busses = buss;
        buss->crc = crc;
        ++bussCount;
    }
    buss->SetSoundBuss(crc, row, columns, count);
}
