// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEngElements.h"

void FECodeListBox::DefaultSelectCallback(FECodeListBox *list) {
    FEColor &selected = list->selectColor;
    FEColor color(selected);
    color.a = (int)(list->blink * 255.0f);
    list->selectColor = color;
}
