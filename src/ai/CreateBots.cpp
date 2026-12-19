// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "LevelAllocationScope.h"
#include "Toilet.h"
#include "GameSettings.h"

extern void *g_pBotMem;
extern int s_BotMemSize;
extern "C" void *DWI_alloc(const char *, int, int);
void *CreateBot(TriggerObject *, int, LevelFileContentsStruct_ *);
void FixDuplicateNames();
void *GetBotMem();

// Scoped view of a 20-byte entry in table_32140. The word at +4
// and the high bit at +0 both exclude a slot. Their meanings are unknown.
struct BotSlot {
    unsigned char flags;
    unsigned char unknown01[3];
    int field04;
    unsigned char unknown08[12];
};

void *CreateBots(TriggerObject *trigger) {
    LevelAllocationScope scope("CreateBots");
    int count = g_GameSettings.profile->players[0].unknown_2[0];
    // GetBotMem also sets s_BotMemSize before the first allocation.
    GetBotMem();
    int bytes = count * s_BotMemSize;
    if (!g_pBotMem)
        g_pBotMem = DWI_alloc("source/BOT/BotMan.cpp:258", bytes, 1024);
    BotSlot *slots = (BotSlot *)g_GameSettings.profile->table_32140;
    LevelFileContentsStruct_ *level = TLT_FindNextResourceByType((TLTResourceID)11, 0);
    void *last = 0;
    int index = 0;
    for (int i = 0; i < count; i++) {
        while (slots[index].field04 || (slots[index].flags & 0x80))
            ++index;
        last = CreateBot(trigger, index, level);
        ++index;
    }
    FixDuplicateNames();
    return last;
}
