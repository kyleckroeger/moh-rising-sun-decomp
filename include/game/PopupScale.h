// AI-assisted GR8E69 reconstruction. See docs/research/frontline-mid.md.
#ifndef GAME_POPUP_SCALE_H
#define GAME_POPUP_SCALE_H
#include "Screen.h"

// The constructor and Reset each have their own copy in the constant pool.
static const double popupBottom __attribute__((section(".rodata.bottom"), aligned(8))) = 89.0;

static inline unsigned short ScalePopupY(const double &value) {
    return (unsigned short)(CScreen::m_sHeightScale * value);
}

static inline unsigned short ScalePopupTop(int margin, double scale) {
    return (unsigned short)(scale * (margin + 1.0));
}
#endif
