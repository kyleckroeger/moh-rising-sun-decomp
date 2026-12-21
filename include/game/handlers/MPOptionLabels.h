#ifndef GAME_MPOPTIONLABELS_H
#define GAME_MPOPTIONLABELS_H
// Four shared list names precede the screen-specific labels in the original pool.
struct MPListNames {
    char map[4], levelPics[12], weapons[12], family[8];
};
static const MPListNames lists __attribute__((section(".rodata.lists"))) = {
    "MAP", "LevelPics", "WeaponSet", "WeapFam"
};
#endif
