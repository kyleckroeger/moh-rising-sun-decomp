// AI-assisted reconstruction from GR8E69. See docs/TriggerObject.md.
#include "TriggerObject.h"
#include "SceneObjects.h"
extern unsigned int g_pNumTriggers;
extern TriggerObject g_pTriggerObjects[];
void DebugMsg(const char *, ...);
static const char idName[] __attribute__((section(".rodata.id_name"), aligned(4))) = { 'I', 'D', 0 };
static const char savePointName[] __attribute__((section(".rodata.save_point_name"), aligned(4))) =
    { 'S', 'a', 'v', 'e', 'P', 'o', 'i', 'n', 't', 'I', 'D', 0 };

void FindPlayerStartTriggerAndCreatePlayer(int player, unsigned int savePoint) {
    TriggerObject *object = g_pTriggerObjects;
    TriggerObject *match = 0;
    TriggerObject *fallback = 0;
    for (unsigned int i = 0; i < g_pNumTriggers; ++i, ++object) {
        if (object->GetNativeBindingType() == 1 && !match && object->GetChildType() == 0x271bd574 &&
            object->GetInt(savePointName) == savePoint) {
            if (object->GetInt(idName) == player) {
                match = object;
                break;
            }
            if (!fallback)
                fallback = object;
        }
    }
    if (!match && !fallback && savePoint) {
        DebugMsg("\n");
        DebugMsg("ERROR! No player starts were found that are linked\n");
        DebugMsg("to save point ID %d.  Please add the associated player\n", savePoint);
        DebugMsg("player start(s) or have your level designers do it.\n");
        DebugMsg("\n");
    }
    if (!match)
        match = fallback;
    if (match)
        CreateObject(match, 0xffff, match->GetNativeBindingType(), match->GetChildType(), (void *)player);
}
