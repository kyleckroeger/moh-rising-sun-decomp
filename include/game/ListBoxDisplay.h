#ifndef GAME_LIST_BOX_DISPLAY_H
#define GAME_LIST_BOX_DISPLAY_H
#include "ShellListBox.h"
#include "FEngObjects.h"
#include "Font.h"
#include <stdio.h>

// Update and CountRows share the field format and truncation marker.
template <int N> struct ListBoxLabel { char name[N]; };
static const ListBoxLabel<16> fieldName __attribute__((section(".rodata.field"))) = {"%sFIELD_%d_%d"};
static const ListBoxLabel<4> dots __attribute__((section(".rodata.dots"))) = {"..."};

static inline void ApplyRowScript(FEObject *object, unsigned long hash) {
    if (object) {
        FEScript *script = object->FindScript(hash);
        if (script && object->currentScript != script) object->SetScript(script, false);
    }
}
#endif
