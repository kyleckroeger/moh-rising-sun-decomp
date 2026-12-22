// AI-assisted reconstruction from GR8E69; see docs/research/frontend-popup-list.md.
#include "ShellManager.h"
#include "Shell.h"
// The record is declared the same way in fenginterface_render.cpp.
struct SPadFlag {
    unsigned short unknown_0;
    unsigned short key;
    unsigned long flag;
};
extern SPadFlag padFlags[];
extern const int numPadFlags; // Inferred name; read-only data at 0x802ad5a4.
unsigned long ShellManager::GetJoyPadMask(unsigned char pad) {
    if (g_inputMgr.badControllerSet) return 0;
    unsigned long mask = 0;
    if (!g_inputMgr.IsReady((signed char)pad)) return 0;
    for (int i = 0; i < numPadFlags; ++i) {
        if (g_inputMgr.GetValue(pad, padFlags[i].key)) {
            mask = padFlags[i].flag;
            break;
        }
    }
    int x = g_inputMgr.GetValue(pad, 0x81);
    int y = g_inputMgr.GetValue(pad, 0x82);
    if (!mask) {
        if (x < -63) mask = 4;
        else if (x > 63) mask = 8;
        else if (y < -63) mask = 1;
        else if (y > 63) mask = 2;
    }
    lastStickX = x;
    lastStickY = y;
    return mask;
}
