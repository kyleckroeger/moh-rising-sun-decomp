// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "ScriptRuntime.h"
#include <string.h>

struct SceneNodeLinkView {
    unsigned char unknown_00[0x1c];
    ISceneNode *next;
};

unsigned char *CollisionTableEntry(EClsnId, EClsnId);

void CBotMan::Init() {
    int actors = 0;
    int botIndex = 0;
    mmgCount = 0;
    for (int i = 0; i < 8; ++i) {
        enemies[i] = 0;
        bots[i] = 0;
    }
    for (int i = 0; i < 8; ++i) {
        (mmgs + i)->gun = 0;
        (mmgs + i)->field08 = 0;
    }
    for (ISceneNode *node = g_scene.firstNode; node; node = ((SceneNodeLinkView *)node)->next) {
        if (node->AsBotObject() || node->AsPlayerObject()) {
            enemies[actors++] = node->GetAIObject();
            if (node->AsBotObject()) {
                CBotObject *bot = (CBotObject *)node;
                bot->botId = botIndex;
                bots[botIndex++] = bot;
            }
        } else if (node->AsStaticObject()) {
            CStaticObject *object = node->AsStaticObject();
            BSObject *script = (BSObject *)((ISceneNode *)object)->GetScriptObject();
            if (script && strcmp("Type11", script->scriptClass->name) == 0) {
                SetupMMG(mmgCount, object, script);
                mmgCount++;
            }
        }
    }
    enemyCount = actors;
    clock = 0.0f;
    for (int i = 0; i < 7; ++i) {
        for (int j = 0; j < 7; ++j) {
            unsigned char *entry = CollisionTableEntry((EClsnId)(31 + 2 * i), (EClsnId)(32 + 2 * j));
            if (i != j)
                *entry = 2;
            entry = CollisionTableEntry((EClsnId)(31 + 2 * i), (EClsnId)(31 + 2 * j));
            if (i != j)
                *entry = 1;
        }
    }
    InitBotAttributes();
}
