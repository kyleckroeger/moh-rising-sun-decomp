#ifndef GAME_HANDLERS_MPBOTBOX_H
#define GAME_HANDLERS_MPBOTBOX_H

struct MPBotBox {
    signed char owner, bot, skin, team;
};
extern MPBotBox PlayerBoxes[4][3];

#endif
