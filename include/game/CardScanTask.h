#ifndef GAME_CARD_SCAN_TASK_H
#define GAME_CARD_SCAN_TASK_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "MemoryCard.h"
// The second table of the handlers that scan memory cards.
struct CMemoryCard::ScanTask {
    virtual ~ScanTask() {}
    virtual void Execute(const char *, unsigned int) = 0;
};
#endif
