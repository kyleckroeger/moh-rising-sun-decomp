#ifndef GAME_MPPROPERTYLABELS_H
#define GAME_MPPROPERTYLABELS_H
// The original label storage is shared by the screen's Init and update methods.
template <int N> struct MenuLabel { char name[N]; };
static const MenuLabel<16> timeText __attribute__((section(".rodata.timeText"))) = {"TimeLimitText"};
static const MenuLabel<8> show __attribute__((section(".rodata.show"))) = {"Show"};
static const MenuLabel<16> killText __attribute__((section(".rodata.killText"))) = {"KillLimitText"};
static const MenuLabel<8> ffOn __attribute__((section(".rodata.ffOn"))) = {"FFOn"};
static const MenuLabel<8> ffOff __attribute__((section(".rodata.ffOff"))) = {"FFOff"};
#endif
