// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
#ifdef DECOMP_COMPARE
#include "PackageHandlers.h"
#include "handlers/MPMenuSetup.h"

void HandlerMPGameOptions::BalanceTeam() {
    int first = 0, second = 0;
    int count = g_GameSettings.profile->unknown_3201c[0];
    MenuPlayer *player = Players();
    for (int i = count; i > 0; --i) {
        if ((player++)->team) ++second;
        else ++first;
    }
    if (count == 1) return;
    if (count == 2 && first > 0 && second > 0) return;
    if (count == 3 && first > 0 && second > 0) return;
    if (count == 4 && first == 2 && second == 2) return;
    int delta = first - second;
    int skin;
    if (delta < 0) {
        skin = 6;
        delta = -delta;
    } else skin = 25;
    delta /= 2;
    for (int i = 0; i < g_GameSettings.profile->unknown_3201c[0]; ++i) {
        if (skin == 6) {
            if (Players()[i].team == 1) {
                Players()[i].skin = skin;
                Players()[i].team = 0;
                if (--delta <= 0) return;
            }
        } else if (Players()[i].team == 0) {
            Players()[i].skin = skin;
            Players()[i].team = 1;
            if (--delta <= 0) return;
        }
    }
}
#endif
