#ifndef GAME_COOP_OPTION_LABELS_H
#define GAME_COOP_OPTION_LABELS_H
struct CoopOptionLabel { char name[8]; };
static const CoopOptionLabel show __attribute__((section(".rodata.show"))) = {"Show"};
#endif
