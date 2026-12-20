// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "PackageHandlers.h"

extern unsigned long SLOT0, SLOT1, SLOT2, SLOT3, SLOT4;
extern unsigned long DMSLOT0, DMSLOT1, DMSLOT2, DMSLOT3, DMSLOT4;
extern unsigned long hSlots[4], hDMSlots[4];
extern unsigned long ID, LEVEL, SAVEPOINT, DATE, BUTTON_PRESSED, PAD_UP, PAD_DOWN, ONPUSH;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        const unsigned long slot0 = SLOT0 = FEHashUpper("Slot0");
        const unsigned long slot1 = SLOT1 = FEHashUpper("Slot1");
        const unsigned long slot2 = SLOT2 = FEHashUpper("Slot2");
        const unsigned long slot3 = SLOT3 = FEHashUpper("Slot3");
        SLOT4 = FEHashUpper("Slot4");
        const unsigned long dmslot0 = DMSLOT0 = FEHashUpper("DMSlot0");
        const unsigned long dmslot1 = DMSLOT1 = FEHashUpper("DMSlot1");
        const unsigned long dmslot2 = DMSLOT2 = FEHashUpper("DMSlot2");
        const unsigned long dmslot3 = DMSLOT3 = FEHashUpper("DMSlot3");
        DMSLOT4 = FEHashUpper("DMSlot4");
        unsigned long *slots = hSlots;
        *slots++ = slot0;
        *slots++ = slot1;
        *slots++ = slot2;
        *slots++ = slot3;
        unsigned long *dmslots = hDMSlots;
        *dmslots++ = dmslot0;
        *dmslots++ = dmslot1;
        *dmslots++ = dmslot2;
        *dmslots++ = dmslot3;
        ID = FEHashUpper("ID");
        LEVEL = FEHashUpper("Level");
        SAVEPOINT = FEHashUpper("Savepoint");
        DATE = FEHashUpper("Date");
        BUTTON_PRESSED = FEHashUpper("Button_Pressed");
        PAD_UP = FEHashUpper("Pad_Up");
        PAD_DOWN = FEHashUpper("Pad_Down");
        ONPUSH = FEHashUpper("OnPush");
    }
}
