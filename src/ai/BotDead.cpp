// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"

void BotDead(CBotObject *bot) {
    if (bot)
        bot->ChangeState((eBotState)0, "Dead!");
}
