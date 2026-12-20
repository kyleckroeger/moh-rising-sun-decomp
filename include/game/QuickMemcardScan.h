// AI-assisted GR8E69 reconstruction. See docs/research/handler-movies.md.
#ifndef GAME_QUICK_MEMCARD_SCAN_H
#define GAME_QUICK_MEMCARD_SCAN_H
#pragma interface
#include "PackageHandlers.h"

class QuickMemcardScan : public CMemoryCard::ScanTask {
  public:
    virtual void Execute(const char *, unsigned int);
};

#endif
