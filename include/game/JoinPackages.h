// The four split-screen and join package names are one 68-byte literal
// pool in shellManager.cpp. See docs/research/frontend-shell-state.md.
#ifndef GAME_JOIN_PACKAGES_H
#define GAME_JOIN_PACKAGES_H
struct JoinPackages {
    char split[16], coop[20], join[12], waiting[20];
};
static const JoinPackages joinPackages = {
    "4WaySplit.fng", "Coop4WaySplit.fng", "MPJoin.fng", "MPWaitingJoin.fng"
};
#endif
