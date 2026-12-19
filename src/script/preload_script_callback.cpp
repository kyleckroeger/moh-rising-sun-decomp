// Codex-assisted adaptation from Frontline src/game/bsutil.cpp (CC0).
// See docs/research/frontline-scripts.md for GR8E69 differences.
#include "Toilet.h"
#include <string.h>

struct BSClass_struct;
int BSFileGetClass(const char *, BSClass_struct **);

void BSUtilPreLoadScriptCallback(LevelFileContentsStruct_ *contents) {
    char name[64];
    BSClass_struct *cls;
    strcpy(name, (const char *)contents->data[0]->value);
    name[strlen(name) - 4] = 0;
    BSFileGetClass(name, &cls);
}
