#ifndef GAME_ONE_PASS_SCAN_H
#define GAME_ONE_PASS_SCAN_H
#pragma interface
// AI-assisted reconstruction from GR8E69. Part of the original Moh3.cpp. The scan task's interface
// is reached only through its table here; the Execute slot is confirmed by this class's table.
#include "CardScanTask.h"

class OnePassScanTask : public CMemoryCard::ScanTask {
  public:
    OnePassScanTask() : done(0) {}
    virtual ~OnePassScanTask();
    virtual void Execute(const char *, unsigned int);
    int done; // +0x04
};
#endif
