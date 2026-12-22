// AI-assisted reconstruction; see docs/research/card-support.md.
#include "RealmcLocale.h"
extern "C" void *memset(void *, int, unsigned int);
namespace Realmc {
unsigned short *GCMessage::LcGetSlotString(int slot) {
    static unsigned short slotA[2] = {'A', 0};
    static unsigned short slotB[2] = {'B', 0};
    if (slot == 1) return slotB;
    return slotA;
}
void GCMessage::LC_SetOptions(int options, int task, char *signature) {
    int choices[16];
    memset(choices, 0, sizeof(choices));
    int count = 0;
    if (options & 1) choices[count++] = 1;
    if (options & 2) choices[count++] = 5;
    if (options & 4) {
        if (task == 6)
            choices[count++] = 3;
        else
            choices[count++] = 2;
    }
    if (options & 8) choices[count++] = 7;
    if ((options & 16) && task == 1) choices[count++] = 4;
    if (options & 32) choices[count++] = 6;
    if (options & 64) choices[count++] = 5;
    if (options & 256) choices[count++] = 9;
    if (options & 128) choices[count++] = 8;
    if (options & 512) choices[count++] = 10;
    optionCount = count;
    optionIDs[0] = choices[0]; optionIDs[1] = choices[1];
    optionIDs[2] = choices[2]; optionIDs[3] = choices[3];
    switch (args[0]) {
    case 0: text = locale->GetString(textID, 0); break;
    case 1: text = locale->GetString(textID, signature, args[1]); break;
    case 2: text = locale->GetString(textID, signature, args[1], args[2]); break;
    case 3: text = locale->GetString(textID, signature, args[1], args[2], args[3]); break;
    case 4: text = locale->GetString(textID, signature, args[1], args[2], args[3], args[4]); break;
    case 7: text = locale->GetString(textID, signature, args[1], args[2], args[3], args[4], args[5], args[6], args[7]); break;
    }
    count = optionCount;
    if (count > 0) optionText[0] = locale->GetString(optionIDs[0], 0);
    if (count > 1) optionText[1] = locale->GetString(optionIDs[1], 0);
    if (count > 2) optionText[2] = locale->GetString(optionIDs[2], 0);
    if (count > 3) optionText[3] = locale->GetString(optionIDs[3], 0);
}
}
