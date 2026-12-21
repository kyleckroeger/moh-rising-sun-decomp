#ifndef GAME_FAVORITE_LABELS_H
#define GAME_FAVORITE_LABELS_H
// Both the event handler and the button helper hash these shared labels.
template <int N> struct FavoriteLabel { char name[N]; };
static const FavoriteLabel<16> addLabel __attribute__((section(".rodata.addLabel"))) = {"FAV_BUTTON_ADD"};
static const FavoriteLabel<20> removeLabel __attribute__((section(".rodata.removeLabel"))) = {"FAV_BUTTON_REM_S"};
#endif
