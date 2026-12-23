// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
#include "PackageHandlers.h"
#include "handlers/MPMenuSetup.h"

// One player of the block; name inferred.
static inline MenuPlayer &Player(int i) { return Players()[i]; }
void HandlerMPGameOptions::BalanceTeam() {
    int first = 0, second = 0;
    int i, count = g_GameSettings.profile->unknown_3201c[0];
    MenuPlayer *player = Players();
    for (i = 0; i < count; ++i) {
        if (player[i].team) ++second;
        else ++first;
    }
    if (count == 1) return;
    if (count == 2 && first > 0 && second > 0) return;
    if (count == 3 && first > 0 && second > 0) return;
    if (count == 4 && first == 2 && second == 2) return;
    int delta = first - second, moves;
    int skin;
    if (delta < 0) {
        skin = 6;
        delta = -delta;
    } else skin = 25;
    moves = delta / 2;
    for (i = 0; i < g_GameSettings.profile->unknown_3201c[0]; ++i) {
        if (skin == 6) {
            if (Player(i).team == 1) {
                Player(i).skin = skin;
                Player(i).team = 0;
                if (--moves <= 0) return;
            }
        } else if (Player(i).team == 0) {
            Player(i).skin = skin;
            Player(i).team = 1;
            if (--moves <= 0) return;
        }
    }
}
