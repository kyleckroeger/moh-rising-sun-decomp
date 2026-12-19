// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include <stdio.h>
#include <string.h>

extern int g_NumBotsCreated;
extern char *g_pBots[7];

struct BotName {
    char name[12];
    signed char count;
};

void FixDuplicateNames() {
    if (g_NumBotsCreated <= 0)
        return;
    BotName names[7];
    for (int i = 0; i < 7; ++i) {
        names[i].name[0] = 0;
        names[i].count = 0;
    }

    int unique = 0;
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        const char *name = ((IMovingSceneNode *)g_pBots[i])->GetName();
        int add = 1;
        for (int j = 0; j < unique; ++j) {
            if (strcmp(names[j].name, name) == 0) {
                names[j].count++;
                add = 0;
                break;
            }
        }
        if (add) {
            strcpy(names[unique].name, name);
            names[unique].count = 1;
            unique++;
        }
    }

    // Number duplicates in descending order. The last keeps its original name.
    char buffer[11] = "";
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        CBotObject *bot = (CBotObject *)g_pBots[i];
        const char *name = ((IMovingSceneNode *)bot)->GetName();
        for (int j = 0; j < unique; ++j) {
            if (strcmp(name, names[j].name) == 0) {
                if (names[j].count == 1)
                    break;

                if (strlen(name) > 9) {
                    strncpy(buffer, name, 9);
                    buffer[9] = '0' + names[j].count;
                    buffer[10] = 0;
                } else {
                    sprintf(buffer, "%s%d", name, names[j].count);
                }
                bot->SetName(buffer);
                names[j].count--;
                break;
            }
        }
    }
}
