// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#ifndef GAME_CARD_HANDLE_H
#define GAME_CARD_HANDLE_H
#include "MemoryCard.h"

// Scoped view of the single reference around g_hMemoryCard.
// EALA::Resource::unknown00 is decremented to decide whether to delete.
struct CardHandle {
    CMemoryCard *card;
    CardHandle() : card(0) {}
    explicit CardHandle(CMemoryCard *value) : card(value) {
        if (card)
            ++card->unknown00;
    }
    enum Init { Allocate };
    explicit CardHandle(Init);
    CMemoryCard *operator->() const { return card; }
    ~CardHandle() {
        CMemoryCard *old = card;
        if (old && --old->unknown00 == 0)
            delete old;
    }
    void operator=(const CardHandle &other) {
        CMemoryCard *old = card;
        if (old != other.card) {
            card = other.card;
            if (card)
                ++card->unknown00;
            if (old && --old->unknown00 == 0)
                delete old;
        }
    }
};
#endif
